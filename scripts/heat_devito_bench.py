#!/usr/bin/env python3
import argparse
import sys
import time
from pathlib import Path

import numpy as np
from devito import configuration

sys.path.insert(0, str(Path(__file__).resolve().parent))
from heat_devito import build_operator, initial_state, positions

DEFAULT_SIZES = [(2000, 500000), (20000, 50000), (100000, 10000), (1000000, 1000)]


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Time the Devito explicit heat step at fixed step counts, in ns per point update."
    )
    parser.add_argument("--sizes", type=int, nargs="+", default=None,
                        help="pairs of N and steps, e.g. --sizes 2000 500000 100000 10000")
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--r", type=float, default=0.4)
    return parser.parse_args(argv)


def bench(n_intervals, steps, runs, r):
    xs = positions(n_intervals, 1.0)
    u0 = initial_state(xs, 1.0, 1)
    dx = 1.0 / n_intervals
    dt = r * dx * dx
    u, op = build_operator(n_intervals, 1.0, 1.0)
    wall, kernel = [], []
    for k in range(runs + 1):
        u.data[:] = 0.0
        u.data[0, :] = u0
        start = time.perf_counter()
        summary = op.apply(time_m=0, time_M=steps - 1, dt=dt)
        elapsed = time.perf_counter() - start
        if k:
            wall.append(elapsed)
            kernel.append(sum(entry.time for entry in summary.values()))
    updates = (n_intervals - 1) * steps
    return np.median(wall) / updates * 1e9, np.median(kernel) / updates * 1e9


def main(argv=None):
    args = parse_args(argv)
    sizes = DEFAULT_SIZES if args.sizes is None else list(zip(args.sizes[::2], args.sizes[1::2]))
    print(f"language={configuration['language']} cflags={' '.join(configuration['compiler'].cflags)}")
    print("| N | steps | wall ns/pt | kernel ns/pt |")
    print("|---|---|---|---|")
    for n_intervals, steps in sizes:
        wall, kernel = bench(n_intervals, steps, args.runs, args.r)
        print(f"| {n_intervals} | {steps} | {wall:.3f} | {kernel:.3f} |", flush=True)


if __name__ == "__main__":
    main()
