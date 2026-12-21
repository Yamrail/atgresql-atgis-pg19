# YamRail/atgresql-atgis-pg19-bench (Read-Only Mirror)

> **Language Authority:** English is the **primary / authoritative** text for this dataset card; Japanese follows as a **secondary, non-authoritative** summary. English prevails on any discrepancy.

## English (Authoritative Primary Dataset Card)

- **Mirror Role**: `READ_ONLY_BENCHMARK_AND_EVIDENCE_MIRROR` (`ONE_WAY_MIRROR_FROM_GITHUB_CANONICAL`)
- **Canonical Source Repository**: `Yamrail/atgresql-atgis-pg19`
- **Local Staged Canonical Commit SHA**: `2d9d8d33789b7a1bb2fb51b688b921053060c4b6` (awaiting `HUMAN_ONLY` sign-off before canonical promotion)
- **Governance Status**: `verdict: HOLD` | `human_gate: HUMAN_ONLY` | `authority_effect: NONE` | `canonical_effect: NONE` | `atg_theorem_claim: NOT_APPLICABLE`
- **License & Boundary Isolation**: **`GPL-2.0-or-later`** (root `LICENSE` staged in R015; frontmatter `gpl-2.0`). Zero cross-linking with `ASSET_01` (`Apache-2.0`) or `AGPL-3.0-*` repositories; integration occurs strictly via out-of-process JSON IPC (`zero_asset01_cross_link: true`, verified in `docs/R007_LICENSE_IPC_BOUNDARY_AUDIT.yaml` and R011 `P2_02`).
- **Hash Integrity Status (`G06`)**: **HOLD (`SHA256SUMS` 15/22 verified, 7 mismatches)** recorded in `APPLY_CHECKLIST.yaml` (`G06_HASH_AND_REVISION_INTEGRITY: HOLD_HASH_INTEGRITY`). Re-signing is deferred until `HUMAN_ONLY` canonical promotion.
- **R011 Isolated Remediation Status (`R011_P2_02`)**: Isolated `CustomScan` safety patch (`SHA-256 056197f7ce4327a5b9c99417630655850008ef808e07a7310bd11ebbefa28da6`) passed T1–T5 & T7 in isolation, replacing unsafe `mmap` sidecar reads with `pread` (**`SIGBUS` eliminated**; measured execution latency delta **`+2.44%` to `+6.37%`** vs baseline `mmap`). Canonical promotion remains `HOLD` / `HUMAN_ONLY`.

### Contents & Known Caveats

- `docs/R007_MMAP_SIDECAR_AND_CUSTOMSCAN_BENCHMARK.yaml`: Pure PostgreSQL 19 `Execution Time` baseline benchmarks on 100,000 and 1,000,000 rows (`PATH_B CustomScan` **3.11x** faster at 100k, **3.44x** faster at 1M vs PostGIS 3.7 `&&`) plus `O_DIRECT` / `posix_fadvise` physical cold I/O measurements. *(Caveat: baseline figures reflect pre-R011 `mmap`; R011 `mmap -> pread` adds `+2.44%` to `+6.37%` while eliminating `SIGBUS`.)*
- `docs/R007_UNKNOWN_STRIPPING_LEDGER.yaml`: Verification ledger for U01–U06 (6/6 stripped).
- `docs/R007_LICENSE_IPC_BOUNDARY_AUDIT.yaml`: `ldd` audit proving zero cross-linking between `ASSET_01` (`Apache-2.0`) and `atgis_pg19_r007.so` (`GPL-2.0-or-later`).
- `docs/R007_POSTGIS_FULL_REGRESS_REPORT.md`: Full upstream PostGIS 3.7.1dev core regression log (149/149 PASS).
- `docs/R007_HUMAN_REVIEW_PACKET.md`: Historical R007 `HUMAN_ONLY` review packet (superseded by R011/R013/R014/R015 `HOLD` status).
- `scripts/recalc_r007.py` & `logs/`: Deterministic independent recalculation script and raw JSON/text evidence logs.

---

## 日本語（副次解説・データセットカード / Secondary — Non-Authoritative）

> 本節は英語版の副次要約です。英日間に齟齬がある場合は**英語（正本）が優先**されます。

- **ミラー役割・正本**: 本データセット（`YamRail/atgresql-atgis-pg19-bench`）は、GitHub 正本リポジトリ（`Yamrail/atgresql-atgis-pg19`、ローカルステージングコミット `2d9d8d33789b7a1bb2fb51b688b921053060c4b6`）からの一方向・読み取り専用ベンチマークおよび証跡ミラーです。
- **ガバナンス判定**: `verdict: HOLD` | `human_gate: HUMAN_ONLY` | `authority_effect: NONE` | `canonical_effect: NONE` | `atg_theorem_claim: NOT_APPLICABLE`（従来の `DEHOLD_CANDIDATE` 記述は撤回し、R011/R013/R014 の `HOLD` 判定へ整合済み）。
- **ライセンス・境界隔離**: **`GPL-2.0-or-later`**（R015 でルート `LICENSE` ステージング済み、フロントマター `gpl-2.0`）。`ASSET_01`（`Apache-2.0`）および `AGPL-3.0-*` とのクロスリンクは 0 件（プロセス外 JSON IPC、`zero_asset01_cross_link: true`、`docs/R007_LICENSE_IPC_BOUNDARY_AUDIT.yaml` および R011 `P2_02` で検証済み）。
- **ハッシュ整合性（`G06`）**: `APPLY_CHECKLIST.yaml` 記録のとおり **`SHA256SUMS` は 15/22 一致（7 件不一致）のため `G06: HOLD_HASH_INTEGRITY`** です（従来の「100% SHA-256 一致」主張は撤回済み）。再署名は `HUMAN_ONLY` 正本昇格後に実施します。
- **R011 隔離修正と計測留保事項（`R011_P2_02`）**: 隔離検証済みの `CustomScan` 修正パッチ（`SHA-256 056197f7ce4327a5b9c99417630655850008ef808e07a7310bd11ebbefa28da6`、T1–T5・T7 合格）により、サイドカー読込を `mmap` から `pread` へ置換し **`SIGBUS` を解消**しました（ベースライン `mmap` 比較の実行時間差分は **`+2.44%`〜`+6.37%`**）。`docs/R007_MMAP_SIDECAR_AND_CUSTOMSCAN_BENCHMARK.yaml` の 100k `3.11x`・1M `3.44x`（対 PostGIS 3.7 `&&`）は R011 修正前 `mmap` 基準値であり、正本昇格は `HUMAN_ONLY` 承認待ちです。
