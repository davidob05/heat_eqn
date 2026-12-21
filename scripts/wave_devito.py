#!/usr/bin/env python3
import numpy as np
from devito import Grid, TimeFunction, Eq, Operator, solve


def main():
    L, c, mode, nx = 1.0, 1.0, 1, 201
    dx = L / (nx - 1)
    dt = 0.5 * dx / c
    nt = 400

    grid = Grid(shape=(nx,), extent=(L,), dtype=np.float64)
    t = grid.stepping_dim
    u = TimeFunction(name="u", grid=grid, time_order=2, space_order=2)

    k = mode * np.pi / L
    xs = np.linspace(0, L, nx)
    u0 = np.sin(k * xs)
    u.data[0, :] = u0
    u.data[1, :] = u0 - 0.5 * (c * k * dt) ** 2 * u0

    pde = u.dt2 - c**2 * u.dx2
    update = Eq(u.forward, solve(pde, u.forward))
    bcs = [Eq(u[t + 1, 0], 0), Eq(u[t + 1, nx - 1], 0)]

    op = Operator([update] + bcs)
    op.apply(time_m=1, time_M=nt - 1, dt=dt)

    t_final = nt * dt
    u_numeric = u.data[nt % 3, :]
    u_exact = np.cos(c * k * t_final) * np.sin(k * xs)
    print(f"t = {t_final:.6f}, max error = {np.max(np.abs(u_numeric - u_exact)):.3e}")


if __name__ == "__main__":
    main()
