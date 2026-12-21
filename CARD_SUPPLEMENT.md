# Dataset Card Supplement — Evidence & Statistical Boundaries (`atgresql-atgis-pg19-bench`)

> **Governance Notice:** `verdict: HOLD` · `human_gate: HUMAN_ONLY` · `authority_effect: NONE` · `canonical_effect: NONE` · `atg_theorem_claim: NOT_APPLICABLE` · `license: GPL-2.0-or-later`  
> **Language Policy:** English is primary/authoritative; Japanese follows as secondary.

## 1. Dataset Index & Counting Basis (A04)
- **Flattened benchmark index (`data/r007_results.jsonl`)**: **13 verified rows** (`size_categories: n<1K`, `0` template rows) extracted directly from `docs/R007_MMAP_SIDECAR_AND_CUSTOMSCAN_BENCHMARK.yaml` (`SHA-256: 099271a182f330a03691b094a936027c1821de33ef1aa8a3bcf8c479cd4bdef0`).
- **Canonical integrity (`G06`)**: Existing `SHA256SUMS` preserved untouched (**`15/22` verified, `7` mismatches — `G06: HOLD_HASH_INTEGRITY`**).

## 2. Explicit Statistical & Execution Boundaries (A07 & R011 `P2_02`)
- **Repetitions & Dispersion**: Reported summaries provide `median`, `iqr`, `p95`, `min`, `max` (and `iterations`/`warmup_discarded` where logged). Sample variance (`variance`), single-core pinning (`single_core_status`), and parametric distribution assumptions (`distribution_assumptions`) are **not documented in the source log** and are preserved strictly as `UNKNOWN`.
- **Speedup Recalculation & R011 `mmap -> pread` Delta**: `recalculated_speedup_over_postgis` is independently recomputed from `postgis_37_bbox.execution_ms.median / path.execution_ms.median` and cross-checked against logged baseline ratios (`3.11x` at 100k, `3.44x` at 1M for `path_b_customscan_lease`). Under R011 `P2_02` (isolated patch `056197f7ce4327a5b9c99417630655850008ef808e07a7310bd11ebbefa28da6`), replacing `mmap` with `pread` eliminates `SIGBUS` with a measured latency delta of **`+2.44%` to `+6.37%`**; canonical promotion remains `HOLD` / `HUMAN_ONLY`.
- **License & IPC Boundary**: **`GPL-2.0-or-later`** (frontmatter `gpl-2.0`) applies to the PostgreSQL/PostGIS C extension mirror; `ASSET_01` (`Apache-2.0`) remains zero cross-linked (`zero_asset01_cross_link: true`) per `docs/R007_LICENSE_IPC_BOUNDARY_AUDIT.yaml`.

---

## 日本語補遺（Secondary — 副次・非正本）

> 本節は英語版の副次要約です。英日間に齟齬がある場合は**英語（正本）が優先**されます。

- **ガバナンス・ライセンス**: `verdict: HOLD` · `human_gate: HUMAN_ONLY` · `authority_effect: NONE` · `canonical_effect: NONE` · `atg_theorem_claim: NOT_APPLICABLE` · **`GPL-2.0-or-later`**（フロントマター `gpl-2.0`）。
- **インデックス・整合性基準（A04 / G06）**: 平坦化ベンチマーク `data/r007_results.jsonl` は `docs/R007_MMAP_SIDECAR_AND_CUSTOMSCAN_BENCHMARK.yaml`（`SHA-256: 099271a182f330a03691b094a936027c1821de33ef1aa8a3bcf8c479cd4bdef0`）から直接抽出した検証済み **13 行**（`size_categories: n<1K`、テンプレート行 `0` 件）。既存 `SHA256SUMS` は未改変保持（**`15/22` 一致・`7` 件不一致のため `G06: HOLD_HASH_INTEGRITY`**）。
- **統計境界・R011 `mmap -> pread` 差分（A07 / R011 `P2_02`）**:
  - 標本分散（`variance`）、単一コア固定（`single_core_status`）、パラメトリック分布仮定（`distribution_assumptions`）は元ログに未記載のため `UNKNOWN` として保持します。
  - PostGIS 3.7 比の再計算速度比は 100k で `3.11x`、1M で `3.44x`（ベースライン `mmap`）。R011 `P2_02` 隔離パッチ（`056197f7ce4327a5b9c99417630655850008ef808e07a7310bd11ebbefa28da6`）による `mmap -> pread` 置換は **`SIGBUS` を解消**し、実測差分は **`+2.44%`〜`+6.37%`** です（正本昇格は `HUMAN_ONLY` 承認待ち）。
  - `ASSET_01`（`Apache-2.0`）とのクロスリンクは 0 件（`zero_asset01_cross_link: true`、`docs/R007_LICENSE_IPC_BOUNDARY_AUDIT.yaml` 準拠）。
