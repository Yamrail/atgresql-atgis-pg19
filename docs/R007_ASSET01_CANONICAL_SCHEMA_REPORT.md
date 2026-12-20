# R007 U05: Ingridge OS (`ASSET_01`) Canonical Schema Alignment Report

## English (Authoritative Primary Report)

- **Canonical Authority**: `Yamrail/ingridge-gen-os` (`f2c07e2f00ee3a891b286592982bc808d492380b`)
- **Schema Alignment**: Zero active references to the retired local mirror schema exist in R007 runtime paths. All Gate 1 evaluations bind directly to `ASSET_01` per-rule-ID strict JSON (`SAFE-011`, `SAFE-016`, `SAFE-026`, `SAFE-031`, `BOX-013`, `BOX-016`, `INFRA-001`), 256-bit SHA-256 pinning, and exit codes `{0, 10, 11, 12, 13}`.
- **Gate 1 Results**: **7 / 7 PASS** (T1 normal pass, T2 SHA-256 tamper/exceeded claim HOLD, T3 expiry/sandbox breach HOLD, T4 retry cap HOLD, T5 fallback TOCTOU chain, T6 6 composite faults HOLD, T7 `SIGKILL` fail-closed HOLD).
- **IPC Latency (N=15)**: Median `629.1 us`, IQR `84.72 us`, p95 `745.97 us`.

## 日本語（副次解説）

# R007 U05: Ingridge OS (ASSET_01) 正本スキーマ完全移行報告書

- **Task ID**: `YR-ATGRESQL-ATGIS-SIDECAR-CUSTOMSCAN-R007`
- **Canonical Authority**: `Yamrail/ingridge-gen-os` (`f2c07e2f00ee3a891b286592982bc808d492380b`)
- **Primary Binary**: `yr-gates` (SHA-256: `daa4c116347d6db52dc7d7a71190eabe9d232047d970abfbf7f0ac63c61ede27`)
- **Governance Status**: `current_verdict: HOLD` -> `target_verdict_after_r007: DEHOLD_CANDIDATE_IF_ALL_UNKNOWNS_STRIPPED` (`HUMAN_ONLY`)

## 1. 旧ローカルミラーの廃止確認（D2 / U05）

R007 実行パス（`ext_atgis_r007/` および `r007_u05_asset01_canonical.py`）において、旧ローカルミラー構造体への参照を完全に排除した。`grep` 監査により、R007 ランタイムおよびテストコード内の参照件数は **0 件** であることを確認した。

## 2. 正本ルール ID 別厳密 JSON スキーマ適合および Gate 1 T1〜T7 再検証

`ASSET_01` 正本（`yr-gates`）のルール ID 別 JSON スキーマ、256 ビット SHA-256 ピン留め検証、および終了コード集合 `{0, 10, 11, 12, 13}` に直接結合し、全 7 試験項目を再実行した。

| 試験 ID | 検証内容 | 実行ルール | 結果 |
|---|---|---|---|
| T1 | 正常権限・有効期限・READ 権限通過 | `SAFE-011`, `SAFE-016`, `BOX-016` | PASS（全件 exit 0） |
| T2 | 256-bit SHA-256 改ざん・未付与スコープ要求 | `SAFE-011` | PASS（全件 exit 11 -> HOLD） |
| T3 | 期限失効・欠損・status モード書込違反 | `SAFE-016`, `BOX-016` | PASS（exit 11 / 13 -> HOLD） |
| T4 | リトライ予算超過 | `SAFE-026` | PASS（exit 11 -> HOLD） |
| T5 | フォールバック権限＋TOCTOU SHA-256 証跡鎖 | `SAFE-011`, `SAFE-031` | PASS（正規 exit 0、改ざん exit 12 -> HOLD） |
| T6 | 複合障害 6 シナリオ貫通 | `SAFE-011/016/031`, `BOX-013/016`, `INFRA-001` | PASS（6/6 全件 HOLD） |
| T7 | `SIGKILL` 強制終了時 fail-closed | `yr-gates` | PASS（rc=-9, stdout=0B -> HOLD） |

- **IPC 往復レイテンシ（N=15、`SAFE-011` PASS）**: 中央値 `629.1 us`、IQR `84.72 us`、p95 `745.97 us`、最大 `745.97 us`。
