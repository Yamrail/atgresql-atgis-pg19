# AtgreSQL / AtGIS R007 Human Review Packet (DEHOLD Candidate)

## English (Authoritative Primary Executive Summary)

- **Order ID**: `YR-ATGRESQL-ATGIS-SIDECAR-CUSTOMSCAN-R007` (Release Staging: `R008`)
- **Governance Status**: `DEHOLD_CANDIDATE (R007 U01–U06 STRIPPED)` | `human_gate: HUMAN_ONLY` | `git_push / hf_upload: BLOCKED_UNTIL_HUMAN_SIGN_OFF`
- **Summary of Stripped Unknowns (6 / 6)**:
  - **U01 (Physical Cold NVMe I/O)**: Measured via `O_DIRECT` (`21.538 ms` initial / `7.341–10.600 ms` steady on 36.58 MB 1M-row sidecar) and `posix_fadvise(POSIX_FADV_DONTNEED)` (`16.223 ms` post-evict vs `7.674 ms` cached).
  - **U02 (Full PostGIS 3.7 Upstream Regression)**: **149 / 149 PASS** (0 failed, 0 skipped) with `atgis_pg19_r007.so` preloaded (`max_locks_per_transaction = 256`).
  - **U03 (TOAST-Bypass Pure Execution Speed)**: PATH_B PostgreSQL 19 `CustomScan` beats PostGIS 3.7 `&&` by **3.11x** on 100k rows (`2.590 ms` vs `8.044 ms`) and **3.44x** on 1M rows (`24.488 ms` vs `84.162 ms`); PATH_A `mmap` beats PostGIS `&&` by **2.78x** on 1M rows (`30.291 ms`).
  - **U04 (SRID Mismatch & Semantic Dimensions)**: **9 / 9 PASS** across row-wise, `mmap`, and `CustomScan` paths.
  - **U05 (`ASSET_01` Canonical Schema)**: **7 / 7 PASS** directly on `ASSET_01` (`f2c07e2f`), zero active references to deprecated mirror schema.
  - **U06 (Sidecar Crash & Epoch Safety)**: **5 / 5 PASS** (stale epoch, 1-bit flip, truncated 8KB page -> 100% HOLD; 4-reader MVCC + atomic swap -> 100% parity; `pg_ctl -m immediate` during active 1M-row CustomScan -> clean WAL replay, 0 SIGSEGV/PANIC).
  - **D1 (License IPC Boundary)**: `ldd` confirms zero cross-linking between `yr-gates` (`Apache-2.0`) and `atgis_pg19_r007.so` (`GPL-2.0-or-later`).
- **Prior Immutable Evidence**: R004 (18/18), R005 (14/14), R006 (21/21), and R007 (25/25) `SHA256SUMS` remain untouched.

## 日本語（副次解説・文化庁「公用文作成の考え方」準拠）

# AtgreSQL / AtGIS 外部 8KB SoA サイドカー・CustomScan 統合および UNKNOWN 剥離検証（R007）人間レビュー用審査資料

- **命令書 ID**: `YR-ATGRESQL-ATGIS-SIDECAR-CUSTOMSCAN-R007`
- **親命令書 ID**: `YR-ATGRESQL-ATGIS-REAL-BINARY-BINDING-R006`
- **作成日**: 2026年12月21日
- **統治状態**: `current_verdict: HOLD` / `target_verdict_after_r007: DEHOLD_CANDIDATE_IF_ALL_UNKNOWNS_STRIPPED` / `human_gate: HUMAN_ONLY`
- **権限・正本影響**: `authority_effect: NONE` / `canonical_effect: NONE` / `atg_theorem_claim: NOT_APPLICABLE` / `production_integration: NOT_AUTHORIZED` / `canonical_promotion: NOT_AUTHORIZED`
- **外部送信制約**: `git_push: PROHIBITED` / `hf_upload: PROHIBITED` / `remote_mutation: PROHIBITED`

## 1. 審査の概要

本資料は、R006 審査で確定した 4 項目の方針（D1 ライセンス厳格 IPC 分離、D2 `ASSET_01` 正本スキーマ統一、D3 PG TOAST 回避による実性能実証、D4 残存 UNKNOWN の完全剥離）に基づき、独立した R007 サンドボックス環境で実装・実測した結果をまとめたものである。R004（18 ファイル）、R005（14 ファイル）、R006（21 ファイル）の原証拠および `SHA256SUMS` は実行前後で一切改変されていないことを確認した。

## 2. 6 項目の UNKNOWN 剥離結果一覧（U01〜U06）

| ID | 対象領域 | R006 時点 | R007 検証結果 | 判定 |
|---|---|---|---|---|
| U01 | 物理コールド NVMe I/O | `UNKNOWN` | `O_DIRECT` および `posix_fadvise(POSIX_FADV_DONTNEED)` の双方で実測成功（36.58 MB サイドカー初回 `O_DIRECT` `21.538 ms`、定常 `7.341–10.600 ms`、`fadvise` 退避後 `16.223 ms` 対キャッシュ済 `7.674 ms`） | STRIPPED（実測済） |
| U02 | PostGIS 3.7 上流全回帰試験 | 8 スイート抜粋のみ | `atgis_pg19_r007.so` を `shared_preload_libraries` に常駐させた PostgreSQL 19.0 上で上流コア全 **149 / 149 試験合格（失敗 0・スキップ 0）** | STRIPPED（全件合格） |
| U03 | PG TOAST 回避実性能 | PostGIS より 1.42〜1.47 倍遅い | **PATH_B `CustomScan` が 10 万行で `3.11 倍`、100 万行で `3.44 倍` PostGIS 標準 `&&` を上回った**（毎クエリ FNV-1a 検証付きでも `1.34〜1.47 倍` 高速） | STRIPPED（優位実証） |
| U04 | SRID 不一致ほか意味論 | 部分的確認 | 行単位・`mmap`・`CustomScan` の全 3 経路で 9/9 意味論次元（SRID 4326/3857/0/-1 不一致、EMPTY、NaN/Inf、反転 BBox）を検証 | STRIPPED（9/9 合格） |
| U05 | `ASSET_01` 正本スキーマ統一 | スキーマ乖離あり | R007 ランタイム内の旧ローカルミラー参照 0 件を確認し、正本 `f2c07e2f` のルール ID 別 JSON・256 ビット SHA-256・終了コード `{0,10,11,12,13}` で Gate 1 全 7 項目合格（中央値 `629.1 us`） | STRIPPED（7/7 合格） |
| U06 | サイドカー障害・エポック安全性 | 未実施 | 期限切れエポック・1 ビット反転・8KB ページ切り詰め全件 `HOLD`、4 並列 MVCC＋原子的ファイル置換 100% 一致、100 万行スキャン中の `pg_ctl -m immediate` 電源断模擬で WAL リカバリ正常完了・`SIGSEGV`/`PANIC` 0 件 | STRIPPED（5/5 合格） |

## 3. 実 PostgreSQL 19.0 + PostGIS 3.7.1dev 純粋実行時間（`Execution Time`）比較

Planning Time およびクライアント往復時間を分離した純粋な PostgreSQL `Execution Time` 中央値（N=11 交互反復、ウォームアップ 2 回除外、全経路でヒット件数 100% 一致）は、以下のとおりであった。

| 実行経路 | 100,000 行（hit=13,690） | 対 PostGIS 比率 | 1,000,000 行（hit=136,900） | 対 PostGIS 比率 |
|---|---:|---:|---:|---:|
| PostGIS 3.7 標準（`&&`） | 8.044 ms | 1.00x | 84.162 ms | 1.00x |
| `atgis_pg19_r007` 行単位評価 | 12.575 ms | 0.64x | — | — |
| PATH_A `mmap`（エポックリース検証） | 10.983 ms | 0.73x | 30.291 ms | 2.78x |
| PATH_A `mmap`（毎クエリ FNV-1a 検証） | 14.221 ms | 0.57x | 63.441 ms | 1.33x |
| **PATH_B `CustomScan`（エポックリース検証）** | **2.59 ms** | **3.11x** | **24.488 ms** | **3.44x** |
| **PATH_B `CustomScan`（毎クエリ FNV-1a 検証）** | **5.986 ms** | **1.34x** | **57.352 ms** | **1.47x** |

なお、100,000 行の PATH_A `mmap` が `10.983 ms` であった理由は、新規 `psql` セッション初回呼び出し時に `atgis_pg19_r007.so`（および `libgeos`/`libproj`）の動的ロード（`dlopen` 約 8.5 ms）を `EXPLAIN ANALYZE` 内で負担したためである。1,000,000 行では同固定費が償却され、PATH_A も `2.78x` の高速化を示した。

## 4. ライセンス IPC 境界監査結果（D1）

`ldd` 監査により、`yr-gates`（`Apache-2.0`）は `libc`/`libgcc_s` のみに依存し `liblwgeom`/PostGIS との静的・動的リンクは皆無であること、また `atgis_pg19_r007.so`（`GPL-2.0-or-later` 対象）は `ASSET_01` / `yr-gates` とのリンクを一切持たないことを確認した。

## 5. 人間審査者（`HUMAN_ONLY`）向け DEHOLD 承認チェックリスト

- [ ] **全 6 件の UNKNOWN 剥離確認**: U01〜U06 のすべてが実測または全件合格へ移行し、残存ブロッキング UNKNOWN が 0 件であることを承認するか。
- [ ] **DEHOLD 判定**: `current_verdict: HOLD` を解除し、次段階（実運用候補設計・並列 CustomScan 拡張・長期ソーク試験等）へ移行することを承認するか。
- [ ] **ビルド対象外モジュールの範囲確認**: PostGIS の任意モジュール（`raster`/`topology`/`sfcgal`/`protobuf`）は今回ビルド対象外であることを許容範囲として承認するか。
