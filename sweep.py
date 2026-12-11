"""Run the Lab 4 cache sweep and export chart-ready CSV data."""

import argparse
import csv
import filecmp
import getpass
from pathlib import Path
import struct
import subprocess
import tempfile


LAB4 = Path(__file__).resolve().parent
SHIFTS = (6, 8, 10, 12, 14, 16, 17)


def read_l1_misses(stats):
    in_l1 = False
    for line in stats.read_text().splitlines():
        if line.startswith("["):
            in_l1 = line.strip() == "[L1]"
        elif in_l1 and line.startswith("Misses:"):
            return int(line.split(":", 1)[1])
    raise ValueError(f"No L1 miss count in {stats}")


def run_converter(pintool, cache_flags, program, edge_list, csr, stats, shift=None):
    command = [
        "pin", "-t", str(pintool), "-o", str(stats), *cache_flags,
        "--", str(LAB4 / program), str(edge_list), str(csr),
    ]
    if shift is not None:
        command.append(str(shift))
    subprocess.run(command, check=True)
    return read_l1_misses(stats)


def sweep_order(pintool, cache_flags, edge_list, shifts, work):
    baseline_csr = work / "baseline.csr"
    baseline = run_converter(
        pintool, cache_flags, "el2csr_orig", edge_list, baseline_csr, work / "baseline.stats"
    )
    with baseline_csr.open("rb") as source:
        vertices, edges = struct.unpack("<QQ", source.read(16))
    if not vertices or not edges or edge_list.stat().st_size != edges * 16:
        raise ValueError(f"CSR header does not match the input edge list {edge_list}")
    if baseline_csr.stat().st_size != 8 * (2 + vertices + edges):
        raise ValueError(f"Unexpected CSR size for {edge_list}")

    blocked = {}
    for shift in shifts:
        blocked_csr = work / f"blocked-{shift}.csr"
        blocked[shift] = run_converter(
            pintool, cache_flags, "el2csr", edge_list, blocked_csr,
            work / f"blocked-{shift}.stats", shift,
        )
        if not filecmp.cmp(baseline_csr, blocked_csr, shallow=False):
            raise ValueError(f"CSR differs from baseline for {edge_list.name}, shift {shift}")
        blocked_csr.unlink()
    return vertices, edges, baseline, blocked


def main():
    user = getpass.getuser()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original", type=Path, default=Path(f"/tmp/{user}-soc-Epinions1.el"))
    parser.add_argument("--shuffled", type=Path, default=Path(f"/tmp/{user}-epinions-shuffled.el"))
    parser.add_argument("--shifts", nargs="+", type=int, default=SHIFTS)
    parser.add_argument("--l1-kib", nargs="+", type=int, default=[32])
    parser.add_argument("--ways", type=int, default=8)
    parser.add_argument("--line-bytes", type=int, default=64)
    parser.add_argument(
        "--pintool", type=Path,
        default=LAB4.parent / "lab2" / "obj-intel64" / "memory-hierarchy.so",
    )
    parser.add_argument("--output", type=Path, default=Path("epinions-sweep.csv"))
    args = parser.parse_args()
    if any(not 0 <= shift <= 31 for shift in args.shifts):
        parser.error("shifts must be between 0 and 31 for the current Lab 4 binning code")
    line = args.line_bytes
    if args.ways < 1 or line < 1 or line & (line - 1):
        parser.error("--ways must be positive and --line-bytes must be a power of two")
    if args.output.exists():
        parser.error(f"{args.output} already exists. Use --output to choose a new CSV.")
    for path in (args.original, args.shuffled, args.pintool, LAB4 / "el2csr_orig", LAB4 / "el2csr"):
        if not path.is_file():
            parser.error(f"Missing file: {path}")

    shifts = sorted(set(args.shifts))
    rows = []
    try:
        for capacity in sorted(set(args.l1_kib)):
            sets, remainder = divmod(capacity * 1024, args.ways * line)
            if sets < 1 or remainder or sets & (sets - 1):
                parser.error(f"{capacity} KiB must yield a positive power-of-two set count")
            cache_flags = [
                "-s", str(sets.bit_length() - 1), "-E", str(args.ways),
                "-b", str(line.bit_length() - 1), "-p", "lru", "-wp", "write-back",
            ]
            results = []
            for order, edge_list in (("original", args.original), ("shuffled", args.shuffled)):
                print(f"Running {order} order at {capacity} KiB L1", flush=True)
                with tempfile.TemporaryDirectory(prefix="lab4-sweep-") as work:
                    results.append(sweep_order(args.pintool, cache_flags, edge_list, shifts, Path(work)))
            vertices, edges, original_base, original_blocked = results[0]
            shuffled_vertices, shuffled_edges, shuffled_base, shuffled_blocked = results[1]
            if (vertices, edges) != (shuffled_vertices, shuffled_edges):
                raise ValueError("Original and shuffled inputs have different graph sizes")
            for shift in shifts:
                bin_size = 1 << shift
                rows.append([
                    bin_size, original_base / edges, original_blocked[shift] / edges,
                    shuffled_base / edges, shuffled_blocked[shift] / edges,
                    shift, (vertices + bin_size - 1) // bin_size, capacity, args.ways, line,
                    vertices, edges, original_base, original_blocked[shift],
                    shuffled_base, shuffled_blocked[shift],
                ])

        with args.output.open("x", newline="", encoding="utf-8") as target:
            writer = csv.writer(target)
            writer.writerow([
                "vertices_per_bin", "original_baseline_l1_misses_per_edge",
                "original_blocked_l1_misses_per_edge", "shuffled_baseline_l1_misses_per_edge",
                "shuffled_blocked_l1_misses_per_edge", "shift", "num_bins", "l1_capacity_kib",
                "l1_ways", "l1_line_bytes", "vertices", "edges",
                "original_baseline_l1_misses", "original_blocked_l1_misses",
                "shuffled_baseline_l1_misses", "shuffled_blocked_l1_misses",
            ])
            writer.writerows(rows)
    except (OSError, ValueError, struct.error, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Error: {error}\n")
    print(f"Wrote {len(rows)} rows to {args.output}")


if __name__ == "__main__":
    main()
