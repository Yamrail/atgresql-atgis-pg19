#![no_std]
#![deny(unsafe_code)]

pub mod core;

#[allow(unsafe_code)]
pub mod ffi {
    use crate::core::{
        eval_bbox_intersects, scan_sidecar_mmap_count, scan_sidecar_page_for_customscan,
        CAtgEvalResult, TRIP_NULL_PTR_OR_LEN,
    };

    #[no_mangle]
    pub extern "C" fn atgis_r007_bbox_intersects_c(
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
        strict_nan_hold: u8,
    ) -> CAtgEvalResult {
        eval_bbox_intersects(
            xmin1, ymin1, xmax1, ymax1, srid1,
            xmin2, ymin2, xmax2, ymax2, srid2,
            strict_nan_hold != 0,
        )
    }

    #[no_mangle]
    pub extern "C" fn atgis_r007_scan_sidecar_mmap_c(
        ptr: *const u8,
        len: usize,
        qxmin: f64,
        qymin: f64,
        qxmax: f64,
        qymax: f64,
        qsrid: i32,
        current_epoch: u64,
        max_stale: u64,
        verify_checksum: u8,
        strict_nan_hold: u8,
    ) -> CAtgEvalResult {
        if ptr.is_null() {
            return CAtgEvalResult::hold(TRIP_NULL_PTR_OR_LEN);
        }
        let buf = unsafe { ::core::slice::from_raw_parts(ptr, len) };
        scan_sidecar_mmap_count(
            buf,
            qxmin, qymin, qxmax, qymax, qsrid,
            current_epoch, max_stale,
            verify_checksum != 0,
            strict_nan_hold != 0,
        )
    }

    #[no_mangle]
    pub extern "C" fn atgis_r007_scan_sidecar_page_c(
        page_ptr: *const u8,
        page_len: usize,
        qxmin: f64,
        qymin: f64,
        qxmax: f64,
        qymax: f64,
        qsrid: i32,
        current_epoch: u64,
        max_stale: u64,
        verify_checksum: u8,
        strict_nan_hold: u8,
        out_offsets: *mut u16,
        out_cap: usize,
    ) -> CAtgEvalResult {
        if page_ptr.is_null() || out_offsets.is_null() {
            return CAtgEvalResult::hold(TRIP_NULL_PTR_OR_LEN);
        }
        let page = unsafe { ::core::slice::from_raw_parts(page_ptr, page_len) };
        let out = unsafe { ::core::slice::from_raw_parts_mut(out_offsets, out_cap) };
        scan_sidecar_page_for_customscan(
            page,
            qxmin, qymin, qxmax, qymax, qsrid,
            current_epoch, max_stale,
            verify_checksum != 0,
            strict_nan_hold != 0,
            out,
        )
    }
}

#[panic_handler]
fn panic(_info: &::core::panic::PanicInfo) -> ! {
    loop {}
}
