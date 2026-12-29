#!/usr/bin/env python3
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
"""Compare two allocation-instrumented appcore builds on the same host."""

import argparse
import csv
from pathlib import Path
from statistics import median
import subprocess
import sys

# Keep both single and multi-watch paths. A local batch has no worker startup.
CASES = (
    ("post", "post", 2, 32, 100000, 256),
    ("batch", "batch", 2, 64, 200000, 256),
    ("local-batch", "batch", 0, 64, 10000000, 256),
    ("tcp", "tcp", 0, 32, 4000, 4096),
    ("udp", "udp", 0, 8, 8000, 256),
)
FIELDS = ("rx", "elapsed_us", "rx_per_s", "p99_upper_us", "errors", "overflows", "alloc", "free")


def sample(binary, case):
    _, kind, workers, window, count, size = case
    cmd = [binary, "--selftest", kind, "--workers", str(workers), "--window", str(window),
           "--count", str(count), "--size", str(size)]
    proc = subprocess.run(cmd, text=True, capture_output=True, timeout=120)
    lines = [s for s in proc.stdout.splitlines() if s.startswith(f"PASS {kind} ")]
    if proc.returncode or len(lines) != 1:
        raise RuntimeError(f"{cmd} failed\n{proc.stdout}\n{proc.stderr}")
    stats = dict(token.split("=", 1) for token in lines[0].split() if "=" in token)
    if (stats.get("tx") != str(count) or stats.get("rx") != str(count) or
            any(stats.get(k) != "0" for k in ("errors", "overflows", "alloc", "free"))):
        raise RuntimeError(f"Incorrect result or missing allocation checks in {binary}\n{lines[0]}")
    return {key: stats[key] for key in FIELDS}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--rounds", type=int, default=9)
    parser.add_argument("--csv", type=Path, required=True, help="new file for individual samples")
    args = parser.parse_args()
    if args.rounds < 1:
        parser.error("--rounds must be positive")
    binaries = (args.baseline.resolve(strict=True), args.candidate.resolve(strict=True))
    labels = ("baseline", "candidate")
    rows = []
    with args.csv.open("x", newline="", encoding="utf-8") as output:
        writer = csv.DictWriter(output, fieldnames=("case", "build", "round", *FIELDS))
        writer.writeheader()
        for n in range(args.rounds + 1):
            for i, case in enumerate(CASES):
                first = (n + i) % 2
                for idx in (first, 1 - first):
                    result = sample(binaries[idx], case)
                    if n:  # exclude the warm-up pair
                        result.update(case=case[0], build=labels[idx], round=n)
                        writer.writerow(result)
                        rows.append(result)
            output.flush()
    summary = csv.writer(sys.stdout, lineterminator="\n")
    summary.writerow(("case", "old_rx_per_s", "new_rx_per_s", "change_pct",
                      "old_p99_upper_us", "new_p99_upper_us"))
    for name, *_ in CASES:
        def compare(field):
            return [median(float(r[field]) for r in rows if r["case"] == name and r["build"] == label)
                    for label in labels]
        old, new = compare("rx_per_s")
        summary.writerow((name, old, new, round((new / old - 1) * 100, 2), *compare("p99_upper_us")))


if __name__ == "__main__":
    main()
