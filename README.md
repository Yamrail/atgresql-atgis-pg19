# AtgreSQL / AtGIS for PostgreSQL 19 & PostGIS 3.7 (`Yamrail/atgresql-atgis-pg19`)

> **Governance Status**: `DEHOLD_CANDIDATE (R007 U01–U06 STRIPPED)` | `human_gate: HUMAN_ONLY` | `production_integration: NOT_AUTHORIZED`  
> **Canonical Control Authority**: `Yamrail/ingridge-gen-os` (`ASSET_01`, commit `f2c07e2f00ee3a891b286592982bc808d492380b`)  
> **License Boundary**: Extension code `GPL-2.0-or-later`; `ASSET_01` (`yr-gates`) `Apache-2.0` (strict out-of-process IPC only; zero static or dynamic cross-linking).

---

## English (Authoritative Primary Specification)

### 1. Overview & Architecture

`Yamrail/atgresql-atgis-pg19` integrates a zero-external-crate `#![no_std]` Rust spatial evaluation core (`#![forbid(unsafe_code)]` on core logic, zero `unwrap()`/`expect()`/`panic!()`) into live **PostgreSQL 19.0** (`REL_19_STABLE` @ `836519b7c4f09ca5a741c1ec29a435924a9e9b8a`) and **PostGIS 3.7.1dev** (`stable-3.7` @ `c9204df56ee54b8f3d74ac23539b2509f6eaa42d`).

Two PostgreSQL TOAST-bypassing execution paths are implemented and benchmarked against native PostGIS 3.7 `&&`:
- **PATH_A (`mmap` 8KB SoA Sidecar)**: Maps an external 8,192-byte page-aligned, Epoch-Scoped Structure-of-Arrays (SoA) sidecar file directly into read-only memory (`MAP_PRIVATE`), verifying epoch lease freshness and optional per-page FNV-1a 64-bit checksums inside the Rust core.
- **PATH_B (PostgreSQL 19 `CustomScan`)**: Hooks `set_rel_pathlist_hook` to register a native `Custom Scan (AtGIS_SoA_CustomScan)` node in PostgreSQL 19's planner and executor, streaming 8KB SoA pages through the Rust core directly into PostgreSQL's `Aggregate` node.

### 2. Strict C ABI & IPC License Separation

- **C ABI Safety**: Rust never calls PostgreSQL `ereport(ERROR)` (`siglongjmp`), never allocates in `MemoryContext`, and never holds PostgreSQL locks. It returns a POD `#[repr(C)] CAtgEvalResult` struct by value; the thin C wrapper unmaps memory and raises `ereport(ERROR)` strictly on the C side when `verdict == HOLD`.
- **License Separation (`D1`)**: `yr-gates` (`Apache-2.0`) and `atgis_pg19_r007.so` (`GPL-2.0-or-later`) communicate solely via out-of-process subprocess stdin/stdout JSON IPC (`exit_code` in `{0, 10, 11, 12, 13}`). `ldd` audit confirms zero cross-linking.
- **Canonical Schema Alignment (`D2` / `U05`)**: All active runtime paths bind directly to `ASSET_01` per-rule-ID strict JSON schemas (`SAFE-011`, `SAFE-016`, `SAFE-026`, `SAFE-031`, `BOX-013`, `BOX-016`, `INFRA-001`) with 256-bit SHA-256 pinning.

### 3. Headline Verified Benchmarks (Pure PostgreSQL `Execution Time` Median, N=11)

| Execution Path | 100,000 Rows (`hit=13,690`) | Speedup vs PostGIS `&&` | 1,000,000 Rows (`hit=136,900`) | Speedup vs PostGIS `&&` |
|---|---:|---:|---:|---:|
| PostGIS 3.7 native (`&&`) | 8.044 ms | 1.00x | 84.162 ms | 1.00x |
| `atgis_pg19_r007` row-wise | 12.575 ms | 0.64x | — | — |
| PATH_A `mmap` (epoch lease) | 10.983 ms | 0.73x | 30.291 ms | 2.78x |
| PATH_A `mmap` (per-query FNV-1a) | 14.221 ms | 0.57x | 63.441 ms | 1.33x |
| **PATH_B `CustomScan` (epoch lease)** | **2.59 ms** | **3.11x** | **24.488 ms** | **3.44x** |
| **PATH_B `CustomScan` (per-query FNV-1a)** | **5.986 ms** | **1.34x** | **57.352 ms** | **1.47x** |

- **Physical Cold NVMe I/O (`U01`)**: `O_DIRECT` (`36.58 MB` 1M-row sidecar) measured `[21.538, 10.600, 9.643, 8.373, 7.341] ms`; `posix_fadvise(POSIX_FADV_DONTNEED)` post-evict read `16.223 ms` vs cached reread `7.674 ms`.
- **Upstream PostGIS 3.7 Regression (`U02`)**: **149 / 149** core tests PASS (0 failed, 0 skipped) with `atgis_pg19_r007.so` preloaded in `shared_preload_libraries` (`max_locks_per_transaction = 256`; optional `raster`/`topology`/`sfcgal`/`protobuf` out of build scope).

### 4. Build & Independent Recalculation

```bash
# 1. Build zero-dependency Rust staticlib
(cd src/rust_core && cargo build --release --offline)

# 2. Compile PostgreSQL 19 extension (requires pg_config and PostGIS liblwgeom.a)
PGINC=$(pg_config --includedir-server)
gcc -fPIC -O2 -Wall -I"$PGINC" -I"$LIBLWGEOM_INC" -c src/pg19_ext/atgis_pg19_r007.c -o atgis_pg19_r007.o
gcc -shared -o atgis_pg19_r007.so atgis_pg19_r007.o src/rust_core/target/release/libatgresql_ffi_r007.a "$LIBLWGEOM_A" -lgeos_c -lproj -lm

# 3. Independently recalculate all benchmark medians and verify SHA256SUMS
python3 scripts/recalc_r007.py
sha256sum -c SHA256SUMS
```

---

## 日本語（副次解説・文化庁「公用文作成の考え方」準拠）

### 1. 概要および構成

本リポジトリ（`Yamrail/atgresql-atgis-pg19`）は、外部クレート依存ゼロの `#![no_std]` Rust 空間評価コア（コア部 `#![forbid(unsafe_code)]`、`unwrap()`/`expect()`/`panic!()` 皆無）を、実働する **PostgreSQL 19.0**（`836519b7`）および **PostGIS 3.7.1dev**（`c9204df`）へ統合する拡張機能と検証証跡を収めたものである。PostgreSQL の TOAST 展開ボトルネックを回避するため、外部 8KB SoA サイドカーを `mmap` で読み込む **PATH_A** および PostgreSQL 19 のネイティブ `CustomScan` ノードを実装した **PATH_B** の二経路を構築した。

### 2. C ABI 安全境界およびライセンス厳格 IPC 分離

- **C ABI 安全境界**: Rust 側は PostgreSQL の `ereport(ERROR)`（`siglongjmp`）やロック取得を行わず、`CAtgEvalResult` 構造体を値返しする。C ラッパのみが `munmap` 完了後に結果を解釈し、`HOLD` 時にエラーを送出する。
- **ライセンス分離（D1）**: `ASSET_01`（`yr-gates`、`Apache-2.0`）と `atgis_pg19_r007.so`（`GPL-2.0-or-later`）は別プロセス間の標準入出力 JSON IPC（終了コード `{0, 10, 11, 12, 13}`）のみで連携し、`ldd` 監査により静的・動的リンクが皆無であることを確認している。

### 3. 主要実測結果の要約

- **実性能（U03）**: 10 万行（ヒット 13,690 件一致）の純粋な PostgreSQL `Execution Time` 中央値で PATH_B `CustomScan` が `2.590 ms`（PostGIS 標準 `&&` の `8.044 ms` に対し **3.11 倍高速**）、100 万行（ヒット 136,900 件一致）では PATH_A `mmap` が `30.291 ms`（**2.78 倍高速**）、PATH_B `CustomScan` が `24.488 ms`（PostGIS 標準 `&&` の `84.162 ms` に対し **3.44 倍高速**）を達成した。
- **物理コールド I/O（U01）**: 36.58 MB サイドカーの `O_DIRECT` 初回読込 `21.538 ms`（定常 `7.341–10.600 ms`）および `posix_fadvise(POSIX_FADV_DONTNEED)` 退避後 `16.223 ms` を実測した。
- **上流回帰試験（U02）**: `atgis_pg19_r007.so` 常駐環境下で PostGIS 3.7 コア全 **149 / 149 試験合格（失敗 0・スキップ 0）** を確認した。
