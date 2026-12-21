#!/usr/bin/env python3
import argparse
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from devito import Grid, TimeFunction, Eq, Operator, solve

sys.path.insert(0, str(Path(__file__).resolve().parent))
from plot import load_blocks

DEFAULT_NS = [10, 20, 40, 80, 160, 320, 640]


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="Explicit heat equation solver in Devito, checked against the exact solution and the C++ Main."
    )
    parser.add_argument("--ns", type=int, nargs="+", default=DEFAULT_NS)
    parser.add_argument("--length", type=float, default=1.0)
    parser.add_argument("--alpha", type=float, default=1.0)
    parser.add_argument("--mode", type=int, default=1)
    parser.add_argument("--T", type=float, default=0.1)
    parser.add_argument("--r-req", type=float, default=0.4)
    parser.add_argument("--exe", type=Path, default=Path("build/release/Main"))
    parser.add_argument("--print-code", action="store_true")
    return parser.parse_args(argv)


def step_parameters(dx, T, alpha, r_req):
    n = math.ceil(T / (r_req * dx * dx / alpha))
    dt = T / n
    return n, dt, alpha * dt / (dx * dx)


def build_operator(n_intervals, length, alpha):
    grid = Grid(shape=(n_intervals + 1,), extent=(length,), dtype=np.float64)
    t = grid.stepping_dim
    u = TimeFunction(name="u", grid=grid, time_order=1, space_order=2)
    update = Eq(u.forward, solve(u.dt - alpha * u.dx2, u.forward))
    bcs = [Eq(u[t + 1, 0], 0.0), Eq(u[t + 1, n_intervals], 0.0)]
    return u, Operator([update] + bcs)


def positions(n_intervals, length):
    return np.arange(n_intervals + 1) / n_intervals * length


def initial_state(xs, length, mode):
    u0 = np.sin(mode * np.pi * xs / length)
    u0[0] = u0[-1] = 0.0
    return u0


def exact_solution(xs, length, mode, alpha, t):
    u = np.exp(-alpha * mode * mode * np.pi * np.pi * t / (length * length)) * initial_state(xs, length, mode)
    return u


def run_devito(n_intervals, args):
    dx = args.length / n_intervals
    n, dt, r = step_parameters(dx, args.T, args.alpha, args.r_req)
    xs = positions(n_intervals, args.length)
    u, op = build_operator(n_intervals, args.length, args.alpha)
    u.data[0, :] = initial_state(xs, args.length, args.mode)
    op.apply(time_m=0, time_M=n - 1, dt=dt)
    return xs, np.array(u.data[n % 2, :]), n, dt, op


def run_cpp(n_intervals, args, csv_dir):
    csv = csv_dir / f"conv{n_intervals}.csv"
    cmd = [
        str(args.exe), "--n-intervals", str(n_intervals), "--length", str(args.length),
        "--alpha", str(args.alpha), "--mode", str(args.mode), "--T", str(args.T),
        "--r-req", str(args.r_req), "--snapshots", "1", "--output", str(csv),
    ]
    subprocess.run(cmd, check=True, capture_output=True, text=True)
    return load_blocks(csv)[-1][:, 2]


def main(argv=None):
    args = parse_args(argv)
    have_cpp = args.exe.exists()
    if not have_cpp:
        print(f"{args.exe} not found, skipping the comparison with C++", file=sys.stderr)

    rows = []
    with tempfile.TemporaryDirectory() as tmp:
        for n_intervals in args.ns:
            xs, u_num, n, dt, op = run_devito(n_intervals, args)
            if args.print_code and n_intervals == args.ns[0]:
                print(op)
            u_ex = exact_solution(xs, args.length, args.mode, args.alpha, args.T)
            dx = args.length / n_intervals
            max_err = np.max(np.abs(u_num - u_ex))
            l2_err = math.sqrt(dx * np.sum((u_num - u_ex) ** 2))
            diff = np.max(np.abs(u_num - run_cpp(n_intervals, args, Path(tmp)))) if have_cpp else float("nan")
            rows.append((n_intervals, dx, n, max_err, l2_err, diff))

    print("| N | dx | time steps | max error | ratio | order | L2 error | max abs(Devito - C++) |")
    print("|---|---|---|---|---|---|---|---|")
    prev = None
    for n_intervals, dx, n, max_err, l2_err, diff in rows:
        if prev is None:
            ratio = order = "-"
        else:
            ratio = f"{prev[1] / max_err:.3f}"
            order = f"{math.log(prev[1] / max_err) / math.log(prev[0] / dx):.2f}"
        print(f"| {n_intervals} | {dx:.6g} | {n} | {max_err:.4e} | {ratio} | {order} | {l2_err:.4e} | {diff:.1e} |")
        prev = (dx, max_err)


if __name__ == "__main__":
    main()
