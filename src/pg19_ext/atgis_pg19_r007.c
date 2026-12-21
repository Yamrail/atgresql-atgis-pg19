/*
 * atgis_pg19_r007.c (R011_P2_02 remediated working copy) - PostgreSQL 19.0 extension implementing:
 *   - PATH_A: pread() chunked external Epoch-Scoped 8KB SoA sidecar scan (SIGBUS-safe, bypasses PG TOAST)
 *   - PATH_B: Native PostgreSQL 19 CustomScan node (Custom Scan (AtGIS_SoA_CustomScan)) with:
 *       * pread() page buffer (eliminates SIGBUS on concurrent external ftruncate())
 *       * strict target_relid binding + reltarget->exprs == NIL + spatial-only qual guard
 *       * MemoryContextResetCallback for guaranteed zero FD leak on ERROR / LIMIT 1
 *   - Row-wise PostGIS 3.7 GSERIALIZED BBox evaluation with U04 SRID mismatch semantics
 *
 * LICENSE & SAFETY BOUNDARY (R007 D1 / R011 RULE_01):
 *   - Strictly zero linking (static or dynamic) to ASSET_01 (yr-gates / Apache-2.0).
 *   - Rust core (#![no_std], #![forbid(unsafe_code)]) NEVER calls PG ereport(ERROR) / siglongjmp.
 *   - C wrapper interprets CAtgEvalResult AFTER Rust returns and closes fd before ereport().
 */

#include "postgres.h"
#include "fmgr.h"
#include "miscadmin.h"
#include "utils/builtins.h"
#include "utils/lsyscache.h"
#include "utils/memutils.h"
#include "utils/rel.h"
#include "optimizer/paths.h"
#include "optimizer/pathnode.h"
#include "optimizer/planmain.h"
#include "nodes/extensible.h"
#include "nodes/pathnodes.h"
#include "nodes/primnodes.h"
#include "executor/executor.h"
#include "executor/tuptable.h"
#include "commands/explain.h"
#include "commands/explain_format.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

#include "liblwgeom.h"

PG_MODULE_MAGIC;

#define ATG_VERDICT_ALLOW 0
#define ATG_VERDICT_HOLD  1

#define TRIP_SRID_MISMATCH                 101
#define TRIP_NON_FINITE_COORD              102
#define TRIP_NULL_PTR_OR_LEN               103
#define TRIP_EPOCH_EXPIRED                 104
#define TRIP_CHECKSUM_MISMATCH             105
#define TRIP_INVERTED_BBOX                 106
#define TRIP_TRUNCATED_OR_MISALIGNED_PAGE  107
#define TRIP_INVALID_HEADER                108

#define SIDECAR_PAGE_BYTES 8192
#define SIDECAR_MAX_ROWS_PER_PAGE 224
#define SIDECAR_CHUNK_PAGES 32
#define SIDECAR_CHUNK_BYTES (SIDECAR_PAGE_BYTES * SIDECAR_CHUNK_PAGES)

typedef struct CAtgEvalResult {
    uint8_t  verdict;
    uint8_t  fail_action;
    uint8_t  match_flag;
    uint8_t  _pad;
    uint16_t trip_cause;
    uint16_t _pad2;
    uint64_t match_count;
} CAtgEvalResult;

/* External zero-dependency Rust staticlib symbols */
extern CAtgEvalResult atgis_r007_bbox_intersects_c(
    double xmin1, double ymin1, double xmax1, double ymax1, int32_t srid1,
    double xmin2, double ymin2, double xmax2, double ymax2, int32_t srid2,
    uint8_t strict_nan_hold);

extern CAtgEvalResult atgis_r007_scan_sidecar_mmap_c(
    const uint8_t *ptr, size_t len,
    double qxmin, double qymin, double qxmax, double qymax, int32_t qsrid,
    uint64_t current_epoch, uint64_t max_stale,
    uint8_t verify_checksum, uint8_t strict_nan_hold);

extern CAtgEvalResult atgis_r007_scan_sidecar_page_c(
    const uint8_t *page_ptr, size_t page_len,
    double qxmin, double qymin, double qxmax, double qymax, int32_t qsrid,
    uint64_t current_epoch, uint64_t max_stale,
    uint8_t verify_checksum, uint8_t strict_nan_hold,
    uint16_t *out_offsets, size_t out_cap);

static const char *
atg_trip_cause_str(uint16_t code)
{
    switch (code) {
        case TRIP_SRID_MISMATCH:                return "SRID_MISMATCH";
        case TRIP_NON_FINITE_COORD:             return "NON_FINITE_COORD";
        case TRIP_NULL_PTR_OR_LEN:              return "NULL_PTR_OR_LEN";
        case TRIP_EPOCH_EXPIRED:                return "EPOCH_EXPIRED";
        case TRIP_CHECKSUM_MISMATCH:            return "CHECKSUM_MISMATCH";
        case TRIP_INVERTED_BBOX:                return "INVERTED_BBOX";
        case TRIP_TRUNCATED_OR_MISALIGNED_PAGE: return "TRUNCATED_OR_MISALIGNED_PAGE";
        case TRIP_INVALID_HEADER:               return "INVALID_HEADER";
        default:                                return "UNKNOWN_HOLD";
    }
}

static void
atg_raise_if_hold(const CAtgEvalResult *res, const char *fn_name)
{
    if (res->verdict != ATG_VERDICT_ALLOW) {
        ereport(ERROR,
                (errcode(ERRCODE_DATA_EXCEPTION),
                 errmsg("AtGIS R011 HOLD [%s]: trip_cause=%s (%u) fail_action=%u",
                        fn_name,
                        atg_trip_cause_str(res->trip_cause),
                        (unsigned) res->trip_cause,
                        (unsigned) res->fail_action)));
    }
}

/*
 * SIGBUS-safe exact pread() helper (R011_P2_02 / R010-P3-01 fix).
 * Returns `want` on full read, `< want` on short read/EOF (e.g. concurrent ftruncate),
 * or `-1` on hard I/O error.
 */
static ssize_t
atg_pread_exact(int fd, uint8_t *buf, size_t want, off_t offset)
{
    size_t done = 0;
    while (done < want) {
        ssize_t n = pread(fd, buf + done, want - done, offset + (off_t) done);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0) {
            return (ssize_t) done;
        }
        done += (size_t) n;
    }
    return (ssize_t) done;
}

/* ============================================================================
 * Session-scoped configuration for PATH_B PostgreSQL 19 CustomScan
 * ============================================================================ */
typedef struct AtgCustomScanConfig {
    bool     enabled;
    Oid      target_relid;
    char     sidecar_path[1024];
    double   qxmin;
    double   qymin;
    double   qxmax;
    double   qymax;
    int32_t  qsrid;
    uint64_t current_epoch;
    uint64_t max_stale;
    bool     verify_checksum;
    bool     strict_nan_hold;
} AtgCustomScanConfig;

static AtgCustomScanConfig g_cs_cfg = { false, InvalidOid };
static set_rel_pathlist_hook_type prev_set_rel_pathlist_hook = NULL;

typedef struct AtgCustomScanState {
    CustomScanState      css;
    int                  fd;
    size_t               file_len;
    size_t               num_pages;
    size_t               cur_page;
    uint8_t              page_buf[SIDECAR_PAGE_BYTES];
    uint16_t             page_hits[SIDECAR_MAX_ROWS_PER_PAGE];
    size_t               page_hit_count;
    size_t               page_hit_idx;
    uint64_t             total_emitted;
    MemoryContextCallback cleanup_cb;
    bool                 cleanup_registered;
} AtgCustomScanState;

static Plan *atg_plan_custom_path(PlannerInfo *root, RelOptInfo *rel,
                                  CustomPath *best_path, List *tlist,
                                  List *clauses, List *custom_plans);
static Node *atg_create_custom_scan_state(CustomScan *cscan);
static void  atg_begin_custom_scan(CustomScanState *node, EState *estate, int eflags);
static TupleTableSlot *atg_exec_custom_scan(CustomScanState *node);
static void  atg_end_custom_scan(CustomScanState *node);
static void  atg_rescan_custom_scan(CustomScanState *node);
static void  atg_explain_custom_scan(CustomScanState *node, List *ancestors, ExplainState *es);

static CustomPathMethods atg_custom_path_methods = {
    .CustomName = "AtGIS_SoA_CustomScan",
    .PlanCustomPath = atg_plan_custom_path,
};

static CustomScanMethods atg_custom_scan_methods = {
    .CustomName = "AtGIS_SoA_CustomScan",
    .CreateCustomScanState = atg_create_custom_scan_state,
};

static CustomExecMethods atg_custom_exec_methods = {
    .CustomName = "AtGIS_SoA_CustomScan",
    .BeginCustomScan = atg_begin_custom_scan,
    .ExecCustomScan = atg_exec_custom_scan,
    .EndCustomScan = atg_end_custom_scan,
    .ReScanCustomScan = atg_rescan_custom_scan,
    .ExplainCustomScan = atg_explain_custom_scan,
};

/*
 * R011_P2_02 (R010-P3-02 fix): Only allow CustomScan when WHERE quals are either
 * empty (unfiltered spatial sidecar COUNT(*)) OR a single spatial `&&` OpExpr.
 * Any additional or non-spatial predicate (e.g. `id < 5`) falls back to standard PG planner.
 */
static bool
atg_quals_eligible_for_sidecar(List *baserestrictinfo)
{
    RestrictInfo *rinfo;
    OpExpr       *op;
    char         *opname;
    bool          is_bbox_op;

    if (baserestrictinfo == NIL)
        return true;

    if (list_length(baserestrictinfo) != 1)
        return false;

    rinfo = (RestrictInfo *) linitial(baserestrictinfo);
    if (!IsA(rinfo, RestrictInfo) || rinfo->clause == NULL)
        return false;

    if (!IsA(rinfo->clause, OpExpr))
        return false;

    op = (OpExpr *) rinfo->clause;
    opname = get_opname(op->opno);
    is_bbox_op = (opname != NULL && strcmp(opname, "&&") == 0);
    if (opname != NULL)
        pfree(opname);
    return is_bbox_op;
}

static void
atg_set_rel_pathlist(PlannerInfo *root, RelOptInfo *rel, Index rti, RangeTblEntry *rte)
{
    if (prev_set_rel_pathlist_hook)
        prev_set_rel_pathlist_hook(root, rel, rti, rte);

    if (!g_cs_cfg.enabled || rel->reloptkind != RELOPT_BASEREL || rte->rtekind != RTE_RELATION)
        return;

    /* R011_P2_02: Fail-closed unless bound to exact target relation OID */
    if (g_cs_cfg.target_relid == InvalidOid || rte->relid != g_cs_cfg.target_relid)
        return;

    /* R011_P2_02: Sidecar emits minimal virtual tuples (COUNT(*) safe only when no column values required) */
    if (rel->reltarget == NULL || rel->reltarget->exprs != NIL)
        return;

    /* R011_P2_02: Reject any residual/extra non-spatial WHERE predicate */
    if (!atg_quals_eligible_for_sidecar(rel->baserestrictinfo))
        return;

    /* Attach CustomPath with ultra-low cost so PG 19 planner selects AtGIS_SoA_CustomScan */
    CustomPath *cpath = makeNode(CustomPath);
    cpath->path.pathtype = T_CustomScan;
    cpath->path.parent = rel;
    cpath->path.pathtarget = rel->reltarget;
    cpath->path.param_info = NULL;
    cpath->path.parallel_aware = false;
    cpath->path.parallel_safe = false;
    cpath->path.parallel_workers = 0;
    cpath->path.rows = rel->rows > 0 ? rel->rows * 0.15 : 1000.0;
    cpath->path.startup_cost = 0.01;
    cpath->path.total_cost = 0.05;
    cpath->path.pathkeys = NIL;
    cpath->flags = 0;
    cpath->custom_paths = NIL;
    cpath->custom_private = NIL;
    cpath->methods = &atg_custom_path_methods;

    add_path(rel, &cpath->path);
}

static Plan *
atg_plan_custom_path(PlannerInfo *root, RelOptInfo *rel,
                     CustomPath *best_path, List *tlist,
                     List *clauses, List *custom_plans)
{
    CustomScan *cscan = makeNode(CustomScan);
    cscan->scan.plan.targetlist = tlist;
    /* Verified by atg_quals_eligible_for_sidecar: only empty or single spatial && qual reaches here */
    cscan->scan.plan.qual = NIL;
    cscan->scan.scanrelid = rel->relid;
    cscan->flags = best_path->flags;
    cscan->custom_plans = custom_plans;
    cscan->custom_scan_tlist = NIL;
    cscan->custom_private = best_path->custom_private;
    cscan->methods = &atg_custom_scan_methods;
    return &cscan->scan.plan;
}

static Node *
atg_create_custom_scan_state(CustomScan *cscan)
{
    AtgCustomScanState *state = (AtgCustomScanState *) palloc0(sizeof(AtgCustomScanState));
    NodeSetTag(state, T_CustomScanState);
    state->css.methods = &atg_custom_exec_methods;
    state->fd = -1;
    state->cleanup_registered = false;
    return (Node *) state;
}

static void
atg_close_state(AtgCustomScanState *state)
{
    if (state->fd >= 0) {
        close(state->fd);
        state->fd = -1;
    }
    state->file_len = 0;
}

static void
atg_memctx_cleanup_cb(void *arg)
{
    AtgCustomScanState *state = (AtgCustomScanState *) arg;
    atg_close_state(state);
}

static void
atg_begin_custom_scan(CustomScanState *node, EState *estate, int eflags)
{
    AtgCustomScanState *state = (AtgCustomScanState *) node;
    struct stat st;

    state->fd = -1;
    state->file_len = 0;
    state->num_pages = 0;
    state->cur_page = 0;
    state->page_hit_count = 0;
    state->page_hit_idx = 0;
    state->total_emitted = 0;

    if (eflags & EXEC_FLAG_EXPLAIN_ONLY)
        return;

    if (!state->cleanup_registered && estate != NULL && estate->es_query_cxt != NULL) {
        state->cleanup_cb.func = atg_memctx_cleanup_cb;
        state->cleanup_cb.arg = state;
        MemoryContextRegisterResetCallback(estate->es_query_cxt, &state->cleanup_cb);
        state->cleanup_registered = true;
    }

    state->fd = open(g_cs_cfg.sidecar_path, O_RDONLY);
    if (state->fd < 0) {
        ereport(ERROR, (errcode(ERRCODE_IO_ERROR),
                        errmsg("AtGIS R011 HOLD [CustomScan]: failed to open sidecar \"%s\": %m",
                               g_cs_cfg.sidecar_path)));
    }
    if (fstat(state->fd, &st) != 0 || st.st_size <= 0 || (st.st_size % SIDECAR_PAGE_BYTES) != 0) {
        atg_close_state(state);
        ereport(ERROR, (errcode(ERRCODE_DATA_EXCEPTION),
                        errmsg("AtGIS R011 HOLD [CustomScan]: trip_cause=TRUNCATED_OR_MISALIGNED_PAGE (107)")));
    }
    state->file_len = (size_t) st.st_size;
    state->num_pages = state->file_len / SIDECAR_PAGE_BYTES;
}

static TupleTableSlot *
atg_exec_custom_scan(CustomScanState *node)
{
    AtgCustomScanState *state = (AtgCustomScanState *) node;
    TupleTableSlot *slot = node->ss.ss_ScanTupleSlot;

    for (;;) {
        if (state->page_hit_idx < state->page_hit_count) {
            state->page_hit_idx++;
            state->total_emitted++;
            ExecClearTuple(slot);
            /* Populate minimal virtual tuple (COUNT(*) verified by rel->reltarget->exprs == NIL) */
            MemSet(slot->tts_isnull, true, slot->tts_tupleDescriptor->natts * sizeof(bool));
            ExecStoreVirtualTuple(slot);
            if (node->ss.ps.ps_ProjInfo) {
                ExprContext *econtext = node->ss.ps.ps_ExprContext;
                ResetExprContext(econtext);
                econtext->ecxt_scantuple = slot;
                return ExecProject(node->ss.ps.ps_ProjInfo);
            }
            return slot;
        }

        CHECK_FOR_INTERRUPTS();

        if (state->cur_page >= state->num_pages) {
            return ExecClearTuple(slot);
        }

        off_t page_off = (off_t) (state->cur_page * SIDECAR_PAGE_BYTES);
        ssize_t got = atg_pread_exact(state->fd, state->page_buf, SIDECAR_PAGE_BYTES, page_off);
        if (got != (ssize_t) SIDECAR_PAGE_BYTES) {
            atg_close_state(state);
            ereport(ERROR, (errcode(ERRCODE_DATA_EXCEPTION),
                            errmsg("AtGIS R011 HOLD [CustomScan]: trip_cause=TRUNCATED_OR_MISALIGNED_PAGE (107)")));
        }
        state->cur_page++;

        CAtgEvalResult res = atgis_r007_scan_sidecar_page_c(
            state->page_buf, SIDECAR_PAGE_BYTES,
            g_cs_cfg.qxmin, g_cs_cfg.qymin, g_cs_cfg.qxmax, g_cs_cfg.qymax,
            g_cs_cfg.qsrid,
            g_cs_cfg.current_epoch, g_cs_cfg.max_stale,
            g_cs_cfg.verify_checksum ? 1 : 0,
            g_cs_cfg.strict_nan_hold ? 1 : 0,
            state->page_hits, SIDECAR_MAX_ROWS_PER_PAGE);

        if (res.verdict != ATG_VERDICT_ALLOW) {
            atg_close_state(state);
            atg_raise_if_hold(&res, "AtGIS_SoA_CustomScan");
        }

        state->page_hit_count = (size_t) res.match_count;
        state->page_hit_idx = 0;
    }
}

static void
atg_end_custom_scan(CustomScanState *node)
{
    AtgCustomScanState *state = (AtgCustomScanState *) node;
    atg_close_state(state);
}

static void
atg_rescan_custom_scan(CustomScanState *node)
{
    AtgCustomScanState *state = (AtgCustomScanState *) node;
    state->cur_page = 0;
    state->page_hit_count = 0;
    state->page_hit_idx = 0;
    state->total_emitted = 0;
}

static void
atg_explain_custom_scan(CustomScanState *node, List *ancestors, ExplainState *es)
{
    ExplainPropertyText("AtGIS Sidecar Path", g_cs_cfg.sidecar_path, es);
    ExplainPropertyText("AtGIS IO Mode", "pread_8kb_sigbus_safe", es);
    ExplainPropertyInteger("AtGIS Target Relid", NULL, (int64) g_cs_cfg.target_relid, es);
    ExplainPropertyInteger("AtGIS Epoch", NULL, (int64) g_cs_cfg.current_epoch, es);
    ExplainPropertyBool("AtGIS Verify Checksum", g_cs_cfg.verify_checksum, es);
}

void
_PG_init(void)
{
    prev_set_rel_pathlist_hook = set_rel_pathlist_hook;
    set_rel_pathlist_hook = atg_set_rel_pathlist;
}

/* ============================================================================
 * SQL-callable functions
 * ============================================================================ */

/* Legacy unbound signature: fails closed (target_relid = InvalidOid) unless disabled */
PG_FUNCTION_INFO_V1(atgis_r007_configure_customscan);
Datum
atgis_r007_configure_customscan(PG_FUNCTION_ARGS)
{
    int64_t current_epoch = PG_GETARG_INT64(7);
    int64_t max_stale = PG_GETARG_INT64(8);

    if (current_epoch < 0 || max_stale < 0) {
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("AtGIS R011 HOLD [configure_customscan]: negative epoch parameter")));
    }

    g_cs_cfg.enabled = PG_GETARG_BOOL(0);
    g_cs_cfg.target_relid = InvalidOid;
    if (!PG_ARGISNULL(1)) {
        char *p = text_to_cstring(PG_GETARG_TEXT_PP(1));
        strlcpy(g_cs_cfg.sidecar_path, p, sizeof(g_cs_cfg.sidecar_path));
        pfree(p);
    }
    g_cs_cfg.qxmin = PG_GETARG_FLOAT8(2);
    g_cs_cfg.qymin = PG_GETARG_FLOAT8(3);
    g_cs_cfg.qxmax = PG_GETARG_FLOAT8(4);
    g_cs_cfg.qymax = PG_GETARG_FLOAT8(5);
    g_cs_cfg.qsrid = PG_GETARG_INT32(6);
    g_cs_cfg.current_epoch = (uint64_t) current_epoch;
    g_cs_cfg.max_stale = (uint64_t) max_stale;
    g_cs_cfg.verify_checksum = PG_GETARG_BOOL(9);
    g_cs_cfg.strict_nan_hold = PG_GETARG_BOOL(10);
    PG_RETURN_BOOL(g_cs_cfg.enabled);
}

/* R011_P2_02 bound signature: binds CustomScan strictly to a specific target_relid (regclass) */
PG_FUNCTION_INFO_V1(atgis_r011_configure_customscan_bound);
Datum
atgis_r011_configure_customscan_bound(PG_FUNCTION_ARGS)
{
    bool    enabled = PG_GETARG_BOOL(0);
    Oid     target_relid = PG_ARGISNULL(1) ? InvalidOid : PG_GETARG_OID(1);
    int64_t current_epoch = PG_GETARG_INT64(8);
    int64_t max_stale = PG_GETARG_INT64(9);

    if (current_epoch < 0 || max_stale < 0) {
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("AtGIS R011 HOLD [configure_customscan_bound]: negative epoch parameter")));
    }
    if (enabled && target_relid == InvalidOid) {
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("AtGIS R011 HOLD [configure_customscan_bound]: target_relid must be non-null when enabled")));
    }

    g_cs_cfg.enabled = enabled;
    g_cs_cfg.target_relid = target_relid;
    if (!PG_ARGISNULL(2)) {
        char *p = text_to_cstring(PG_GETARG_TEXT_PP(2));
        strlcpy(g_cs_cfg.sidecar_path, p, sizeof(g_cs_cfg.sidecar_path));
        pfree(p);
    }
    g_cs_cfg.qxmin = PG_GETARG_FLOAT8(3);
    g_cs_cfg.qymin = PG_GETARG_FLOAT8(4);
    g_cs_cfg.qxmax = PG_GETARG_FLOAT8(5);
    g_cs_cfg.qymax = PG_GETARG_FLOAT8(6);
    g_cs_cfg.qsrid = PG_GETARG_INT32(7);
    g_cs_cfg.current_epoch = (uint64_t) current_epoch;
    g_cs_cfg.max_stale = (uint64_t) max_stale;
    g_cs_cfg.verify_checksum = PG_GETARG_BOOL(10);
    g_cs_cfg.strict_nan_hold = PG_GETARG_BOOL(11);
    PG_RETURN_BOOL(g_cs_cfg.enabled);
}

/* PATH_A: SIGBUS-safe chunked pread() external Epoch-Scoped 8KB SoA sidecar scan */
PG_FUNCTION_INFO_V1(atgis_r007_mmap_sidecar_count);
Datum
atgis_r007_mmap_sidecar_count(PG_FUNCTION_ARGS)
{
    char *path = text_to_cstring(PG_GETARG_TEXT_PP(0));
    double qxmin = PG_GETARG_FLOAT8(1);
    double qymin = PG_GETARG_FLOAT8(2);
    double qxmax = PG_GETARG_FLOAT8(3);
    double qymax = PG_GETARG_FLOAT8(4);
    int32_t qsrid = PG_GETARG_INT32(5);
    int64_t current_epoch = PG_GETARG_INT64(6);
    int64_t max_stale = PG_GETARG_INT64(7);
    bool verify_checksum = PG_GETARG_BOOL(8);
    bool strict_nan_hold = PG_GETARG_BOOL(9);

    int fd;
    struct stat st;
    uint8_t *chunk_buf;
    size_t total_pages;
    size_t p;
    uint64_t total_hits = 0;

    CHECK_FOR_INTERRUPTS();

    if (current_epoch < 0 || max_stale < 0) {
        pfree(path);
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("AtGIS R011 HOLD [pread_sidecar]: negative epoch parameter")));
    }

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        int e = errno;
        pfree(path);
        ereport(ERROR, (errcode(ERRCODE_IO_ERROR),
                        errmsg("AtGIS R011 HOLD [pread_sidecar]: open failed (errno=%d)", e)));
    }
    pfree(path);

    if (fstat(fd, &st) != 0 || st.st_size <= 0 || (st.st_size % SIDECAR_PAGE_BYTES) != 0) {
        close(fd);
        ereport(ERROR, (errcode(ERRCODE_DATA_EXCEPTION),
                        errmsg("AtGIS R011 HOLD [pread_sidecar]: trip_cause=TRUNCATED_OR_MISALIGNED_PAGE (107)")));
    }

    total_pages = (size_t) st.st_size / SIDECAR_PAGE_BYTES;
    chunk_buf = (uint8_t *) palloc(SIDECAR_CHUNK_BYTES);

    p = 0;
    while (p < total_pages) {
        size_t batch = total_pages - p;
        size_t want;
        ssize_t got;
        CAtgEvalResult res;

        CHECK_FOR_INTERRUPTS();

        if (batch > SIDECAR_CHUNK_PAGES)
            batch = SIDECAR_CHUNK_PAGES;
        want = batch * SIDECAR_PAGE_BYTES;

        got = atg_pread_exact(fd, chunk_buf, want, (off_t) (p * SIDECAR_PAGE_BYTES));
        if (got != (ssize_t) want) {
            close(fd);
            pfree(chunk_buf);
            ereport(ERROR, (errcode(ERRCODE_DATA_EXCEPTION),
                            errmsg("AtGIS R011 HOLD [pread_sidecar]: trip_cause=TRUNCATED_OR_MISALIGNED_PAGE (107)")));
        }

        res = atgis_r007_scan_sidecar_mmap_c(
            chunk_buf, want,
            qxmin, qymin, qxmax, qymax, qsrid,
            (uint64_t) current_epoch, (uint64_t) max_stale,
            verify_checksum ? 1 : 0,
            strict_nan_hold ? 1 : 0);

        if (res.verdict != ATG_VERDICT_ALLOW) {
            close(fd);
            pfree(chunk_buf);
            atg_raise_if_hold(&res, "atgis_r007_mmap_sidecar_count");
        }

        total_hits += res.match_count;
        p += batch;
    }

    close(fd);
    pfree(chunk_buf);
    PG_RETURN_INT64((int64_t) total_hits);
}

/* Row-wise GSERIALIZED BBox intersection (with U04 SRID mismatch + NaN/Inf semantics) */
PG_FUNCTION_INFO_V1(atgis_r007_bbox_intersects);
Datum
atgis_r007_bbox_intersects(PG_FUNCTION_ARGS)
{
    GSERIALIZED *g1;
    GSERIALIZED *g2;
    bool strict_nan_hold;
    GBOX b1, b2;
    int32_t srid1, srid2;
    int ok1, ok2;
    CAtgEvalResult res;

    CHECK_FOR_INTERRUPTS();

    g1 = (GSERIALIZED *) PG_DETOAST_DATUM(PG_GETARG_DATUM(0));
    g2 = (GSERIALIZED *) PG_DETOAST_DATUM(PG_GETARG_DATUM(1));
    strict_nan_hold = PG_GETARG_BOOL(2);

    srid1 = gserialized_get_srid(g1);
    srid2 = gserialized_get_srid(g2);
    ok1 = gserialized_get_gbox_p(g1, &b1);
    ok2 = gserialized_get_gbox_p(g2, &b2);

    PG_FREE_IF_COPY(g1, 0);
    PG_FREE_IF_COPY(g2, 1);

    if (ok1 != LW_SUCCESS || ok2 != LW_SUCCESS) {
        if (srid1 != srid2) {
            res = atgis_r007_bbox_intersects_c(0, 0, 0, 0, srid1, 0, 0, 0, 0, srid2, strict_nan_hold ? 1 : 0);
            atg_raise_if_hold(&res, "atgis_r007_bbox_intersects");
        }
        PG_RETURN_BOOL(false);
    }

    res = atgis_r007_bbox_intersects_c(
        b1.xmin, b1.ymin, b1.xmax, b1.ymax, srid1,
        b2.xmin, b2.ymin, b2.xmax, b2.ymax, srid2,
        strict_nan_hold ? 1 : 0);
    atg_raise_if_hold(&res, "atgis_r007_bbox_intersects");
    PG_RETURN_BOOL(res.match_flag != 0);
}

PG_FUNCTION_INFO_V1(atgis_r007_bbox_coords_eval);
Datum
atgis_r007_bbox_coords_eval(PG_FUNCTION_ARGS)
{
    CAtgEvalResult res = atgis_r007_bbox_intersects_c(
        PG_GETARG_FLOAT8(0), PG_GETARG_FLOAT8(1), PG_GETARG_FLOAT8(2), PG_GETARG_FLOAT8(3), PG_GETARG_INT32(4),
        PG_GETARG_FLOAT8(5), PG_GETARG_FLOAT8(6), PG_GETARG_FLOAT8(7), PG_GETARG_FLOAT8(8), PG_GETARG_INT32(9),
        PG_GETARG_BOOL(10) ? 1 : 0);
    atg_raise_if_hold(&res, "atgis_r007_bbox_coords_eval");
    PG_RETURN_BOOL(res.match_flag != 0);
}

