# R007 U02: PostGIS 3.7.1dev Full Upstream Core Regression Report (PostgreSQL 19.0 + Preloaded `atgis_pg19_r007.so`)

## English (Authoritative Primary Report)

- **Task ID**: `YR-ATGRESQL-ATGIS-SIDECAR-CUSTOMSCAN-R007`
- **PostgreSQL**: `19.0` (`836519b7c4f09ca5a741c1ec29a435924a9e9b8a`)
- **PostGIS**: `3.7.1dev` (`c9204df56ee54b8f3d74ac23539b2509f6eaa42d`, `--without-raster --without-topology --without-sfcgal --without-protobuf`)
- **Preloaded Extension**: `shared_preload_libraries = '$libdir/atgis_pg19_r007'`
- **Result (`max_locks_per_transaction = 256`)**: **149 / 149 PASS (0 failed, 0 skipped)**; zero regressions attributable to `atgis_pg19_r007.so`.
- **Control Experiment Note**: Under the default `max_locks_per_transaction = 64` (`max_connections = 32`), upstream `regress/core/tickets` (`#6110`, 500-partition transaction) hit `ERROR: out of shared memory` identically both WITH and WITHOUT `atgis_pg19_r007.so`. Raising `max_locks_per_transaction = 256` with `atgis_pg19_r007.so` preloaded yielded 149/149 PASS.
- **Full 149-Suite Execution Log**: Recorded verbatim in `logs/r007_u02_postgis_full_regress_149.log` and summarized below.

## 日本語（副次解説）

# R007 U02: PostGIS 3.7.1dev 上流コア全回帰試験報告書（PostgreSQL 19.0 + `atgis_pg19_r007.so` 常駐環境）

- **Task ID**: `YR-ATGRESQL-ATGIS-SIDECAR-CUSTOMSCAN-R007`
- **PostgreSQL**: `19.0` (`836519b7c4f09ca5a741c1ec29a435924a9e9b8a`)
- **PostGIS**: `3.7.1dev` (`c9204df56ee54b8f3d74ac23539b2509f6eaa42d`, `--without-raster --without-topology --without-sfcgal --without-protobuf`)
- **Preloaded Extension**: `shared_preload_libraries = '.../atgis_pg19_r007.so'` (SHA-256: `8f99e1430a3575dea8052c9babd42d67bd3af45edfdf106719ec15a17c5eee07`)

## 1. 実行結果サマリ

- **最終結果（`max_locks_per_transaction = 256`、`atgis_pg19_r007.so` プリロード有効）**:
  - **実行テスト数**: `149`
  - **合格（PASS）**: `149`
  - **失敗（FAIL）**: `0`
  - **スキップ（SKIP）**: `0`
  - **`atgis_pg19_r007.so` 起因の回帰件数**: `0`

## 2. 初期実行時の `max_locks_per_transaction` 調査記録（対照実験）

初期のデフォルト設定（`max_locks_per_transaction = 64`、`max_connections = 32`）で実行した際、`regress/core/tickets` 内の `#6110`（500 パーティション一括作成）が PostgreSQL の共有ロックテーブル上限（`ERROR: out of shared memory`）に到達し、後続の `typmod` および `uninstall` に波及した（149 件中 3 件失敗）。`atgis_pg19_r007.so` をプリロードから外した素の PostgreSQL 19.0 + PostGIS 3.7.1dev でも完全に同一の 3 件が失敗することを対照実験（`logs/r007_u02_baseline_no_atgis.log`）で確認したうえで、`max_locks_per_transaction = 256` へ引き上げて `atgis_pg19_r007.so` プリロード有効のまま再実行し、**149 / 149 全件合格（失敗 0）** を達成した。

## 3. 全 149 スイート実行ログ一覧（省略なし）

```text
regress/core/x3d_empty_polyhedral_patch .. ok in 10 ms
regress/core/affine .. ok in 13 ms
regress/core/azimuth .. ok in 18 ms
regress/core/bestsrid .. ok in 9 ms
regress/core/binary .. ok in 52 ms
regress/core/cache_bbox_type .. ok in 19 ms
regress/core/boundary .. ok in 11 ms
regress/core/box2d .. ok in 10 ms
regress/core/catmullrom .. ok in 10 ms
regress/core/chaikin .. ok in 13 ms
regress/core/clean .. ok in 31 ms
regress/core/clipbybox2d .. ok in 19 ms
regress/core/cluster .. ok in 18 ms
regress/core/computed_columns .. ok in 292 ms
regress/core/ctors .. ok in 10 ms
regress/core/curvetoline .. ok in 10 ms
regress/core/delaunaytriangles .. ok in 10 ms
regress/core/dump .. ok in 10 ms
regress/core/dumppoints .. ok in 10 ms
regress/core/dumpsegments .. ok in 11 ms
regress/core/empty .. ok in 10 ms
regress/core/estimatedextent .. ok in 94 ms
regress/core/statistics_privileges .. ok in 214 ms
regress/core/filterm .. ok in 9 ms
regress/core/fixedoverlay .. ok in 12 ms
regress/core/flatgeobuf .. ok in 78 ms
regress/core/forcecurve .. ok in 8 ms
regress/core/frechet .. ok in 9 ms
regress/core/generate_points .. ok in 9 ms
regress/core/generate_points_multipolygon .. ok in 9 ms
regress/core/geography .. ok in 89 ms
regress/core/geography_centroid .. ok in 23 ms
regress/core/geography_covers .. ok in 28 ms
regress/core/geometric_median .. ok in 11 ms
regress/core/geos310 .. ok in 9 ms
regress/core/geos38 .. ok in 12 ms
regress/core/geos39 .. ok in 13 ms
regress/core/geos_noop .. ok in 10 ms
regress/core/hausdorff .. ok in 9 ms
regress/core/in_encodedpolyline .. ok in 8 ms
regress/core/in_flatgeobuf .. ok in 20 ms
regress/core/in_geohash .. ok in 10 ms
regress/core/in_gml .. ok in 224 ms
regress/core/in_kml .. ok in 18 ms
regress/core/in_marc21 .. ok in 16 ms
regress/core/iscollection .. ok in 11 ms
regress/core/isvaliddetail .. ok in 10 ms
regress/core/legacy .. ok in 380 ms
regress/core/letters .. ok in 12 ms
regress/core/lwgeom_regress .. ok in 34 ms
regress/core/measures .. ok in 27 ms
regress/core/minimum_bounding_circle .. ok in 15 ms
regress/core/minimum_clearance .. ok in 10 ms
regress/core/node .. ok in 13 ms
regress/core/normalize .. ok in 11 ms
regress/core/offsetcurve .. ok in 11 ms
regress/core/operators .. ok in 14 ms
regress/core/orientation .. ok in 12 ms
regress/core/oriented_envelope .. ok in 10 ms
regress/core/out_flatgeobuf .. ok in 12 ms
regress/core/out_geography .. ok in 14 ms
regress/core/out_geojson .. ok in 31 ms
regress/core/out_geometry .. ok in 25 ms
regress/core/out_gml .. ok in 9 ms
regress/core/out_marc21 .. ok in 47 ms
regress/core/point_coordinates .. ok in 10 ms
regress/core/polygonize .. ok in 8 ms
regress/core/polyhedralsurface .. ok in 9 ms
regress/core/postgis_full_version .. ok in 26 ms
regress/core/unpackaged_schema ... ok in 19 ms
regress/core/postgis_type_name .. ok in 14 ms
regress/core/quantize_coordinates .. ok in 9 ms
regress/core/regress .. ok in 51 ms
regress/core/regress_bdpoly .. ok in 11 ms
regress/core/regress_brin_index .. ok in 371 ms
regress/core/regress_brin_index_3d .. ok in 219 ms
regress/core/regress_brin_index_geography .. ok in 133 ms
regress/core/regress_buffer_params .. ok in 10 ms
regress/core/regress_gist_index_nd .. ok in 224 ms
regress/core/regress_index .. ok in 879 ms
regress/core/regress_index_nulls .. ok in 52 ms
regress/core/regress_lrs .. ok in 16 ms
regress/core/regress_management .. ok in 111 ms
regress/core/regress_ogc .. ok in 21 ms
regress/core/regress_ogc_cover .. ok in 11 ms
regress/core/regress_ogc_prep .. ok in 14 ms
regress/core/regress_proj_4890 .. ok in 30 ms
regress/core/regress_proj_adhoc .. ok in 275 ms
regress/core/regress_proj_basic .. ok in 49 ms
regress/core/regress_proj_cache_overflow .. ok in 62 ms
regress/core/regress_proj_pipeline .. ok in 210 ms
regress/core/regress_selectivity .. ok in 39 ms
regress/core/relate .. ok in 48 ms
regress/core/relatematch .. ok in 11 ms
regress/core/remove_irrelevant_points_for_view .. ok in 11 ms
regress/core/removepoint .. ok in 10 ms
regress/core/remove_repeated_points .. ok in 148 ms
regress/core/remove_small_parts .. ok in 11 ms
regress/core/reverse .. ok in 12 ms
regress/core/scroll .. ok in 11 ms
regress/core/setpoint .. ok in 11 ms
regress/core/sharedpaths .. ok in 9 ms
regress/core/simplify .. ok in 11 ms
regress/core/simplifyvw .. ok in 12 ms
regress/core/size .. ok in 19 ms
regress/core/snap .. ok in 12 ms
regress/core/snaptogrid .. ok in 16 ms
regress/core/split .. ok in 13 ms
regress/core/sql-mm-circularstring .. ok in 36 ms
regress/core/sql-mm-compoundcurve .. ok in 28 ms
regress/core/sql-mm-curvepoly .. ok in 29 ms
regress/core/sql-mm-general .. ok in 11 ms
regress/core/sql-mm-multicurve .. ok in 37 ms
regress/core/sql-mm-multisurface .. ok in 27 ms
regress/core/sql-mm-serialize .. ok in 41 ms
regress/core/subdivide .. ok in 2494 ms
regress/core/summary .. ok in 14 ms
regress/core/swapordinates .. ok in 16 ms
regress/core/temporal .. ok in 12 ms
regress/core/temporal_knn .. ok in 60 ms
regress/core/tickets .. ok in 3458 ms
regress/core/findextent .. ok in 22 ms
regress/core/triangulatedsurface .. ok in 10 ms
regress/core/twkb .. ok in 12 ms
regress/core/typmod .. ok in 1268 ms
regress/core/unaryunion .. ok in 15 ms
regress/core/union .. ok in 154 ms
regress/core/voronoi .. ok in 13 ms
regress/core/wkb .. ok in 21 ms
regress/core/wkt .. ok in 20 ms
regress/core/wmsservers .. ok in 75 ms
regress/core/wrapx .. ok in 20 ms
regress/core/nurbs_eval .. ok in 24 ms
regress/core/nurbs_wkt .. ok in 16 ms
regress/core/nurbs_wkb .. ok in 14 ms
regress/core/nurbs_bbox .. ok in 12 ms
regress/core/geos311 .. ok in 15 ms
regress/core/relate_bnr .. ok in 68 ms
regress/core/interrupt .. ok in 136 ms
regress/core/interrupt_relate .. ok in 1320 ms
regress/core/interrupt_buffer .. ok in 131 ms
regress/core/interrupt_median .. ok in 121 ms
regress/core/in_geojson .. ok in 30 ms
regress/core/regress_spgist_index_2d .. ok in 160 ms
regress/core/regress_spgist_index_3d .. ok in 385 ms
regress/core/regress_spgist_index_nd .. ok in 310 ms
regress/core/regress_spgist_index_empty .. ok in 857 ms
regress/core/uninstall .. ok (5614)
regress/core/x3d_empty_polyhedral_patch .. ok in 11 ms
regress/core/affine .. ok in 17 ms
regress/core/azimuth .. ok in 23 ms
regress/core/bestsrid .. ok in 11 ms
regress/core/binary .. ok in 69 ms
regress/core/cache_bbox_type .. ok in 19 ms
regress/core/boundary .. ok in 12 ms
regress/core/box2d .. ok in 12 ms
regress/core/catmullrom .. ok in 10 ms
regress/core/chaikin .. ok in 13 ms
regress/core/clean .. ok in 104 ms
regress/core/clipbybox2d .. ok in 36 ms
regress/core/cluster .. ok in 24 ms
regress/core/computed_columns .. ok in 297 ms
regress/core/ctors .. ok in 12 ms
regress/core/curvetoline .. ok in 12 ms
regress/core/delaunaytriangles .. ok in 12 ms
regress/core/dump .. ok in 12 ms
regress/core/dumppoints .. ok in 13 ms
regress/core/dumpsegments .. ok in 12 ms
regress/core/empty .. ok in 14 ms
regress/core/estimatedextent .. ok in 159 ms
regress/core/statistics_privileges .. ok in 251 ms
regress/core/filterm .. ok in 11 ms
regress/core/fixedoverlay .. ok in 17 ms
regress/core/flatgeobuf .. ok in 127 ms
regress/core/forcecurve .. ok in 11 ms
regress/core/frechet .. ok in 10 ms
regress/core/generate_points .. ok in 15 ms
regress/core/generate_points_multipolygon .. ok in 12 ms
regress/core/geography .. ok in 116 ms
regress/core/geography_centroid .. ok in 20 ms
regress/core/geography_covers .. ok in 28 ms
regress/core/geometric_median .. ok in 11 ms
regress/core/geos310 .. ok in 11 ms
regress/core/geos38 .. ok in 9 ms
regress/core/geos39 .. ok in 11 ms
regress/core/geos_noop .. ok in 9 ms
regress/core/hausdorff .. ok in 10 ms
regress/core/in_encodedpolyline .. ok in 10 ms
regress/core/in_flatgeobuf .. ok in 23 ms
regress/core/in_geohash .. ok in 10 ms
regress/core/in_gml .. ok in 231 ms
regress/core/in_kml .. ok in 17 ms
regress/core/in_marc21 .. ok in 15 ms
regress/core/iscollection .. ok in 10 ms
regress/core/isvaliddetail .. ok in 11 ms
regress/core/legacy .. ok in 401 ms
regress/core/letters .. ok in 16 ms
regress/core/lwgeom_regress .. ok in 31 ms
regress/core/measures .. ok in 27 ms
regress/core/minimum_bounding_circle .. ok in 12 ms
regress/core/minimum_clearance .. ok in 11 ms
regress/core/node .. ok in 11 ms
regress/core/normalize .. ok in 9 ms
regress/core/offsetcurve .. ok in 11 ms
regress/core/operators .. ok in 15 ms
regress/core/orientation .. ok in 15 ms
regress/core/oriented_envelope .. ok in 10 ms
regress/core/out_flatgeobuf .. ok in 11 ms
regress/core/out_geography .. ok in 15 ms
regress/core/out_geojson .. ok in 28 ms
regress/core/out_geometry .. ok in 29 ms
regress/core/out_gml .. ok in 12 ms
regress/core/out_marc21 .. ok in 56 ms
regress/core/point_coordinates .. ok in 11 ms
regress/core/polygonize .. ok in 10 ms
regress/core/polyhedralsurface .. ok in 14 ms
regress/core/postgis_full_version .. ok in 30 ms
regress/core/unpackaged_schema ... ok in 19 ms
regress/core/postgis_type_name .. ok in 17 ms
regress/core/quantize_coordinates .. ok in 10 ms
regress/core/regress .. ok in 56 ms
regress/core/regress_bdpoly .. ok in 15 ms
regress/core/regress_brin_index .. ok in 366 ms
regress/core/regress_brin_index_3d .. ok in 225 ms
regress/core/regress_brin_index_geography .. ok in 141 ms
regress/core/regress_buffer_params .. ok in 15 ms
regress/core/regress_gist_index_nd .. ok in 235 ms
regress/core/regress_index .. ok in 957 ms
regress/core/regress_index_nulls .. ok in 63 ms
regress/core/regress_lrs .. ok in 15 ms
regress/core/regress_management .. ok in 118 ms
regress/core/regress_ogc .. ok in 22 ms
regress/core/regress_ogc_cover .. ok in 12 ms
regress/core/regress_ogc_prep .. ok in 15 ms
regress/core/regress_proj_4890 .. ok in 30 ms
regress/core/regress_proj_adhoc .. ok in 272 ms
regress/core/regress_proj_basic .. ok in 50 ms
regress/core/regress_proj_cache_overflow .. ok in 67 ms
regress/core/regress_proj_pipeline .. ok in 221 ms
regress/core/regress_selectivity .. ok in 50 ms
regress/core/relate .. ok in 42 ms
regress/core/relatematch .. ok in 9 ms
regress/core/remove_irrelevant_points_for_view .. ok in 11 ms
regress/core/removepoint .. ok in 11 ms
regress/core/remove_repeated_points .. ok in 171 ms
regress/core/remove_small_parts .. ok in 12 ms
regress/core/reverse .. ok in 13 ms
regress/core/scroll .. ok in 10 ms
regress/core/setpoint .. ok in 10 ms
regress/core/sharedpaths .. ok in 11 ms
regress/core/simplify .. ok in 9 ms
regress/core/simplifyvw .. ok in 9 ms
regress/core/size .. ok in 9 ms
regress/core/snap .. ok in 10 ms
regress/core/snaptogrid .. ok in 18 ms
regress/core/split .. ok in 14 ms
regress/core/sql-mm-circularstring .. ok in 39 ms
regress/core/sql-mm-compoundcurve .. ok in 31 ms
regress/core/sql-mm-curvepoly .. ok in 32 ms
regress/core/sql-mm-general .. ok in 11 ms
regress/core/sql-mm-multicurve .. ok in 47 ms
regress/core/sql-mm-multisurface .. ok in 34 ms
regress/core/sql-mm-serialize .. ok in 66 ms
regress/core/subdivide .. ok in 2569 ms
regress/core/summary .. ok in 15 ms
regress/core/swapordinates .. ok in 12 ms
regress/core/temporal .. ok in 14 ms
regress/core/temporal_knn .. ok in 39 ms
regress/core/tickets .. ok in 3764 ms
regress/core/findextent .. ok in 20 ms
regress/core/triangulatedsurface .. ok in 14 ms
regress/core/twkb .. ok in 16 ms
regress/core/typmod .. ok in 1385 ms
regress/core/unaryunion .. ok in 15 ms
regress/core/union .. ok in 163 ms
regress/core/voronoi .. ok in 14 ms
regress/core/wkb .. ok in 22 ms
regress/core/wkt .. ok in 23 ms
regress/core/wmsservers .. ok in 62 ms
regress/core/wrapx .. ok in 23 ms
regress/core/nurbs_eval .. ok in 26 ms
regress/core/nurbs_wkt .. ok in 18 ms
regress/core/nurbs_wkb .. ok in 19 ms
regress/core/nurbs_bbox .. ok in 15 ms
regress/core/geos311 .. ok in 18 ms
regress/core/relate_bnr .. ok in 73 ms
regress/core/interrupt .. ok in 141 ms
regress/core/interrupt_relate .. ok in 1377 ms
regress/core/interrupt_buffer .. ok in 131 ms
regress/core/interrupt_median .. ok in 122 ms
regress/core/in_geojson .. ok in 30 ms
regress/core/regress_spgist_index_2d .. ok in 180 ms
regress/core/regress_spgist_index_3d .. ok in 402 ms
regress/core/regress_spgist_index_nd .. ok in 372 ms
regress/core/regress_spgist_index_empty .. ok in 942 ms
regress/core/uninstall .. ok (5614)
```
