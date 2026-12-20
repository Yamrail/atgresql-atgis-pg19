CREATE OR REPLACE FUNCTION atgis_r007_configure_customscan(
    boolean, text,
    double precision, double precision, double precision, double precision, integer,
    bigint, bigint, boolean, boolean)
RETURNS boolean
AS '$libdir/atgis_pg19_r007',
   'atgis_r007_configure_customscan'
LANGUAGE C VOLATILE;

CREATE OR REPLACE FUNCTION atgis_r007_mmap_sidecar_count(
    text,
    double precision, double precision, double precision, double precision, integer,
    bigint, bigint, boolean DEFAULT true, boolean DEFAULT false)
RETURNS bigint
AS '$libdir/atgis_pg19_r007',
   'atgis_r007_mmap_sidecar_count'
LANGUAGE C VOLATILE STRICT;

CREATE OR REPLACE FUNCTION atgis_r007_bbox_intersects(geometry, geometry, boolean DEFAULT false)
RETURNS boolean
AS '$libdir/atgis_pg19_r007',
   'atgis_r007_bbox_intersects'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OR REPLACE FUNCTION atgis_r007_bbox_coords_eval(
    double precision, double precision, double precision, double precision, integer,
    double precision, double precision, double precision, double precision, integer,
    boolean DEFAULT true)
RETURNS boolean
AS '$libdir/atgis_pg19_r007',
   'atgis_r007_bbox_coords_eval'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;
