#!/usr/bin/env python3
"""Independent deterministic recalculation & SHA-256 verification script for R007/R008."""
import hashlib
import json
import os
import statistics
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG_DIR = os.path.join(ROOT, "logs")


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def recompute_stats(values):
    s = sorted(values)
    q1, _, q3 = statistics.quantiles(s, n=4)
    p95 = s[min(len(s) - 1, int(0.95 * len(s)))]
    return {
        "n": len(s),
        "median": round(statistics.median(s), 3),
        "iqr": round(q3 - q1, 3),
        "p95": round(p95, 3),
        "min": round(s[0], 3),
        "max": round(s[-1], 3),
    }


def main():
    u05 = json.load(open(os.path.join(LOG_DIR, "r007_u05_asset01_results.json")))
    u03 = json.load(open(os.path.join(LOG_DIR, "r007_u03_bench_raw.json")))
    u04_06 = json.load(open(os.path.join(LOG_DIR, "r007_u04_u06_results.json")))
    u01_100k = json.load(open(os.path.join(LOG_DIR, "r007_u01_cold_io_100k.json")))
    u01_1m = json.load(open(os.path.join(LOG_DIR, "r007_u01_cold_io_1m.json")))
    reg_log = open(os.path.join(LOG_DIR, "r007_u02_postgis_full_regress_149.log")).read()

    assert u05["all_7_pass"] is True
    assert u04_06["u04_all_9_pass"] is True
    assert u04_06["u06_all_5_pass"] is True
    assert u01_100k["o_direct_supported"] is True and u01_1m["o_direct_supported"] is True
    assert "Run tests: 149" in reg_log and "Failed: 0" in reg_log

    for scale_key in ("scale_100k", "scale_1m"):
        sc = u03[scale_key]
        for mode, s_list in sc["raw_samples"].items():
            es = recompute_stats([x["execution_ms"] for x in s_list])
            assert abs(es["median"] - sc["summary"][mode]["execution_ms"]["median"]) < 0.002

    sha_path = os.path.join(ROOT, "SHA256SUMS")
    checked = 0
    if os.path.isfile(sha_path):
        for line in open(sha_path):
            line = line.strip()
            if not line:
                continue
            expected, rel = line.split(None, 1)
            actual = sha256_file(os.path.join(ROOT, rel))
            if actual != expected:
                print(f"SHA256 MISMATCH: {rel}", file=sys.stderr)
                sys.exit(1)
            checked += 1
    print(f"RECALC_R007_PORTABLE_OK (sha256_verified={checked})")


if __name__ == "__main__":
    main()
