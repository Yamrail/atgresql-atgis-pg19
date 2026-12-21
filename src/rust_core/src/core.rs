#![no_std]
#![forbid(unsafe_code)]

/// Canonical AtGIS R007/R011 evaluation verdicts (no deprecated local mirror schema).
pub const ATG_VERDICT_ALLOW: u8 = 0;
pub const ATG_VERDICT_HOLD: u8 = 1;

pub const TRIP_NONE: u16 = 0;
pub const TRIP_SRID_MISMATCH: u16 = 101;
pub const TRIP_NON_FINITE_COORD: u16 = 102;
pub const TRIP_NULL_PTR_OR_LEN: u16 = 103;
pub const TRIP_EPOCH_EXPIRED: u16 = 104;
pub const TRIP_CHECKSUM_MISMATCH: u16 = 105;
pub const TRIP_INVERTED_BBOX: u16 = 106;
pub const TRIP_TRUNCATED_OR_MISALIGNED_PAGE: u16 = 107;
pub const TRIP_INVALID_HEADER: u16 = 108;

pub const FAIL_ACTION_NONE: u8 = 0;
pub const FAIL_ACTION_HOLD_CLOSED: u8 = 1;

pub const SIDECAR_PAGE_BYTES: usize = 8192;
pub const SIDECAR_MAX_ROWS_PER_PAGE: usize = 224;
pub const OFF_XMIN: usize = 32;
pub const OFF_YMIN: usize = 32 + 224 * 8;      // 1824
pub const OFF_XMAX: usize = 32 + 224 * 16;     // 3616
pub const OFF_YMAX: usize = 32 + 224 * 24;     // 5408
pub const OFF_SRID: usize = 32 + 224 * 32;     // 7200

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct CAtgEvalResult {
    pub verdict: u8,
    pub fail_action: u8,
    pub match_flag: u8,
    pub _pad: u8,
    pub trip_cause: u16,
    pub _pad2: u16,
    pub match_count: u64,
}

impl CAtgEvalResult {
    #[inline]
    pub const fn allow(match_flag: u8, match_count: u64) -> Self {
        Self {
            verdict: ATG_VERDICT_ALLOW,
            fail_action: FAIL_ACTION_NONE,
            match_flag,
            _pad: 0,
            trip_cause: TRIP_NONE,
            _pad2: 0,
            match_count,
        }
    }

    #[inline]
    pub const fn hold(trip_cause: u16) -> Self {
        Self {
            verdict: ATG_VERDICT_HOLD,
            fail_action: FAIL_ACTION_HOLD_CLOSED,
            match_flag: 0,
            _pad: 0,
            trip_cause,
            _pad2: 0,
            match_count: 0,
        }
    }
}

#[inline]
pub fn fnv1a_64(bytes: &[u8]) -> u64 {
    let mut h: u64 = 0xcbf29ce484222325;
    let mut i: usize = 0;
    while i < bytes.len() {
        h ^= bytes[i] as u64;
        h = h.wrapping_mul(0x100000001b3);
        i += 1;
    }
    h
}

#[inline]
fn read_u32_le(b: &[u8], off: usize) -> u32 {
    u32::from_le_bytes([b[off], b[off + 1], b[off + 2], b[off + 3]])
}

#[inline]
fn read_i32_le(b: &[u8], off: usize) -> i32 {
    i32::from_le_bytes([b[off], b[off + 1], b[off + 2], b[off + 3]])
}

#[inline]
fn read_u64_le(b: &[u8], off: usize) -> u64 {
    u64::from_le_bytes([
        b[off], b[off + 1], b[off + 2], b[off + 3],
        b[off + 4], b[off + 5], b[off + 6], b[off + 7],
    ])
}

#[inline]
fn read_f64_le(b: &[u8], off: usize) -> f64 {
    f64::from_le_bytes([
        b[off], b[off + 1], b[off + 2], b[off + 3],
        b[off + 4], b[off + 5], b[off + 6], b[off + 7],
    ])
}

/// Row-wise 2D BBox intersection with full U04 SRID mismatch + NaN/Inf + inverted bbox semantics.
#[inline]
pub fn eval_bbox_intersects(
    xmin1: f64,
    ymin1: f64,
    xmax1: f64,
    ymax1: f64,
    srid1: i32,
    xmin2: f64,
    ymin2: f64,
    xmax2: f64,
    ymax2: f64,
    srid2: i32,
    strict_nan_hold: bool,
) -> CAtgEvalResult {
    if srid1 != srid2 {
        return CAtgEvalResult::hold(TRIP_SRID_MISMATCH);
    }
    let all_finite = xmin1.is_finite()
        && ymin1.is_finite()
        && xmax1.is_finite()
        && ymax1.is_finite()
        && xmin2.is_finite()
        && ymin2.is_finite()
        && xmax2.is_finite()
        && ymax2.is_finite();
    if !all_finite {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_NON_FINITE_COORD)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }
    if xmin1 > xmax1 || ymin1 > ymax1 || xmin2 > xmax2 || ymin2 > ymax2 {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_INVERTED_BBOX)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }
    let overlaps = !(xmax1 < xmin2 || xmax2 < xmin1 || ymax1 < ymin2 || ymax2 < ymin1);
    let flag = if overlaps { 1u8 } else { 0u8 };
    CAtgEvalResult::allow(flag, flag as u64)
}

/// Validate a single 8KB SoA sidecar page header, epoch lease, and optional FNV-1a checksum.
#[inline]
fn validate_sidecar_page(
    page: &[u8],
    current_epoch: u64,
    max_stale: u64,
    verify_checksum: bool,
) -> Result<usize, u16> {
    if page.len() != SIDECAR_PAGE_BYTES {
        return Err(TRIP_TRUNCATED_OR_MISALIGNED_PAGE);
    }
    if page[0] != b'A' || page[1] != b'T' || page[2] != b'G' || page[3] != b'8' {
        return Err(TRIP_INVALID_HEADER);
    }
    let version = read_u32_le(page, 4);
    if version != 1 {
        return Err(TRIP_INVALID_HEADER);
    }
    let page_epoch = read_u64_le(page, 8);
    if current_epoch < page_epoch || (current_epoch - page_epoch) > max_stale {
        return Err(TRIP_EPOCH_EXPIRED);
    }
    let row_count = u16::from_le_bytes([page[24], page[25]]) as usize;
    if row_count > SIDECAR_MAX_ROWS_PER_PAGE {
        return Err(TRIP_INVALID_HEADER);
    }
    if verify_checksum {
        let expected_hash = read_u64_le(page, 16);
        let actual_hash = fnv1a_64(&page[32..SIDECAR_PAGE_BYTES]);
        if actual_hash != expected_hash {
            return Err(TRIP_CHECKSUM_MISMATCH);
        }
    }
    Ok(row_count)
}

/// PATH_A: Multi-page scan over resident Epoch-Scoped 8KB SoA sidecar buffer (bypasses PG TOAST completely).
pub fn scan_sidecar_mmap_count(
    buf: &[u8],
    qxmin: f64,
    qymin: f64,
    qxmax: f64,
    qymax: f64,
    qsrid: i32,
    current_epoch: u64,
    max_stale: u64,
    verify_checksum: bool,
    strict_nan_hold: bool,
) -> CAtgEvalResult {
    if buf.is_empty() || (buf.len() % SIDECAR_PAGE_BYTES) != 0 {
        return CAtgEvalResult::hold(TRIP_TRUNCATED_OR_MISALIGNED_PAGE);
    }
    if !(qxmin.is_finite() && qymin.is_finite() && qxmax.is_finite() && qymax.is_finite()) {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_NON_FINITE_COORD)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }
    if qxmin > qxmax || qymin > qymax {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_INVERTED_BBOX)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }

    let num_pages = buf.len() / SIDECAR_PAGE_BYTES;
    let mut total_hits: u64 = 0;
    let mut p: usize = 0;
    while p < num_pages {
        let base = p * SIDECAR_PAGE_BYTES;
        let page = &buf[base..base + SIDECAR_PAGE_BYTES];
        let row_count = match validate_sidecar_page(page, current_epoch, max_stale, verify_checksum) {
            Ok(n) => n,
            Err(trip) => return CAtgEvalResult::hold(trip),
        };
        let mut i: usize = 0;
        while i < row_count {
            let s = read_i32_le(page, OFF_SRID + i * 4);
            if s != qsrid {
                return CAtgEvalResult::hold(TRIP_SRID_MISMATCH);
            }
            let x0 = read_f64_le(page, OFF_XMIN + i * 8);
            let y0 = read_f64_le(page, OFF_YMIN + i * 8);
            let x1 = read_f64_le(page, OFF_XMAX + i * 8);
            let y1 = read_f64_le(page, OFF_YMAX + i * 8);
            if !(x0.is_finite() && y0.is_finite() && x1.is_finite() && y1.is_finite()) {
                if strict_nan_hold {
                    return CAtgEvalResult::hold(TRIP_NON_FINITE_COORD);
                }
                i += 1;
                continue;
            }
            if x0 > x1 || y0 > y1 {
                if strict_nan_hold {
                    return CAtgEvalResult::hold(TRIP_INVERTED_BBOX);
                }
                i += 1;
                continue;
            }
            if !(x1 < qxmin || qxmax < x0 || y1 < qymin || qymax < y0) {
                total_hits += 1;
            }
            i += 1;
        }
        p += 1;
    }
    CAtgEvalResult::allow(if total_hits > 0 { 1 } else { 0 }, total_hits)
}

/// PATH_B (CustomScan): Scan a single 8KB SoA page and emit matching row offsets into `out_offsets`.
/// R011_P2_02 (R010-P3-03 fix): enforces identical query & per-row inverted-BBox parity with PATH_A.
pub fn scan_sidecar_page_for_customscan(
    page: &[u8],
    qxmin: f64,
    qymin: f64,
    qxmax: f64,
    qymax: f64,
    qsrid: i32,
    current_epoch: u64,
    max_stale: u64,
    verify_checksum: bool,
    strict_nan_hold: bool,
    out_offsets: &mut [u16],
) -> CAtgEvalResult {
    let row_count = match validate_sidecar_page(page, current_epoch, max_stale, verify_checksum) {
        Ok(n) => n,
        Err(trip) => return CAtgEvalResult::hold(trip),
    };
    if out_offsets.len() < row_count {
        return CAtgEvalResult::hold(TRIP_NULL_PTR_OR_LEN);
    }
    if !(qxmin.is_finite() && qymin.is_finite() && qxmax.is_finite() && qymax.is_finite()) {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_NON_FINITE_COORD)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }
    if qxmin > qxmax || qymin > qymax {
        return if strict_nan_hold {
            CAtgEvalResult::hold(TRIP_INVERTED_BBOX)
        } else {
            CAtgEvalResult::allow(0, 0)
        };
    }
    let mut hits: usize = 0;
    let mut i: usize = 0;
    while i < row_count {
        let s = read_i32_le(page, OFF_SRID + i * 4);
        if s != qsrid {
            return CAtgEvalResult::hold(TRIP_SRID_MISMATCH);
        }
        let x0 = read_f64_le(page, OFF_XMIN + i * 8);
        let y0 = read_f64_le(page, OFF_YMIN + i * 8);
        let x1 = read_f64_le(page, OFF_XMAX + i * 8);
        let y1 = read_f64_le(page, OFF_YMAX + i * 8);
        if !(x0.is_finite() && y0.is_finite() && x1.is_finite() && y1.is_finite()) {
            if strict_nan_hold {
                return CAtgEvalResult::hold(TRIP_NON_FINITE_COORD);
            }
            i += 1;
            continue;
        }
        if x0 > x1 || y0 > y1 {
            if strict_nan_hold {
                return CAtgEvalResult::hold(TRIP_INVERTED_BBOX);
            }
            i += 1;
            continue;
        }
        if !(x1 < qxmin || qxmax < x0 || y1 < qymin || qymax < y0) {
            out_offsets[hits] = i as u16;
            hits += 1;
        }
        i += 1;
    }
    CAtgEvalResult::allow(if hits > 0 { 1 } else { 0 }, hits as u64)
}

