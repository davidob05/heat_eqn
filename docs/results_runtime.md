# Runtime results

Measured against the predictions in [predictions.md](predictions.md) (section "Predicted run time"). Same setup: `N = 2000`, `L = 1`, `alpha = 1`, `T = 0.1`, mode 1. Time is the `advance_state` loop only, from `src/bench/bench.cpp` (5 runs per scheme after one warm-up run, single-threaded).

## Hardware and build

```
$ lscpu | grep "Model name"
Model name:                              AMD Ryzen AI 9 365 w/ Radeon 880M
$ nproc
20
$ free -h
               total        used        free      shared  buff/cache   available
Mem:            30Gi       7.5Gi        13Gi       242Mi        10Gi        22Gi
Swap:          8.0Gi          0B       8.0Gi
```

Compiler: g++ 13.3.0 (Ubuntu 24.04).

The CPU has 10 cores (4 Zen 5 at up to 5.09 GHz and 6 Zen 5c at up to 3.32 GHz) and 20 threads; `nproc` reports threads. The clock logged during the default-build runs was about 5.05 GHz.

| Build | Flags | Directory |
|---|---|---|
| Release | `-O3 -DNDEBUG` | `build/release` |
| Release, no auto-vectorisation | `-fno-tree-vectorize -O3 -DNDEBUG` | `build/release-novec` |

## Results

| Scheme | Steps | `dt` | Predicted max error | Measured median max error |
|---|---|---|---|---|
| Explicit | 800,001 | 1.25e-7 | 1.5e-7 | 1.51e-7 |
| Backward Euler | 18,291 | 5.47e-6 | 1.0e-5 | 1.00e-5 |
| Crank-Nicolson | 55 | 1.818e-3 | 9.8e-6 | 9.80e-6 |

Release (`-O3`):

| Scheme | Predicted time | Measured median | Minimum | Maximum | Measured / predicted |
|---|---|---|---|---|---|
| Explicit | about 840 ms | 0.478 s | 0.478 s | 0.479 s | 0.57 |
| Backward Euler | about 300 ms | 0.362 s | 0.361 s | 0.362 s | 1.21 |
| Crank-Nicolson | about 1.0 ms | 1.10 ms | 1.10 ms | 1.13 ms | 1.10 |

Release with `-fno-tree-vectorize`:

| Scheme | Predicted time | Measured median | Minimum | Maximum | Measured / predicted |
|---|---|---|---|---|---|
| Explicit | about 840 ms | 0.656 s | 0.640 s | 0.690 s | 0.78 |
| Backward Euler | about 300 ms | 0.371 s | 0.370 s | 0.374 s | 1.24 |
| Crank-Nicolson | about 1.0 ms | 1.15 ms | 1.15 ms | 1.16 ms | 1.15 |

The prediction did not separate the two builds, so both tables use the same predicted times.

Both tables hold unpinned runs. A repeat of the default (vectorised) build pinned to CPU 0 (a Zen 5 core, maximum 5.09 GHz) agreed with the tables to within 0.2% for the explicit and Backward Euler schemes and moved by 4% for Crank-Nicolson, whose loop is about 1 ms. The no-vectorisation build was not repeated pinned.

Per-step cost (median time / steps), Release: Backward Euler 0.362 s / 18,291 = 19.8 µs, Crank-Nicolson 1.10 ms / 55 = 20.0 µs. Without vectorisation: Backward Euler 20.3 µs, Crank-Nicolson 21.0 µs.

| Ratio | Predicted | Measured (Release) | Measured (no vectorisation) |
|---|---|---|---|
| Explicit / Backward Euler | about 2.8 (range 1.3 to 2.8) | 1.32 | 1.77 |

## Why the results differ from the predictions

### Explicit time (0.478 s measured, 840 ms predicted)

The explicit scheme ran faster than predicted (0.478 s against 840 ms). Two effects account for this. First, the flop rate assumed in the prediction was too low. The prediction used 2 flops per cycle at 5 GHz. The measured clock was about 5.05 GHz, so the clock assumption was accurate to within 1%. The inner loop of `time_step` performs 3 additions, 1 subtraction and 1 multiplication per point (read from the disassembly of `build/release/Bench` and `build/release-novec/Bench`; the compiler turns `2.0*curr` into `curr + curr`), which matches the count of 5 flops per point used in the prediction, so the compiler did not reduce the arithmetic. The scalar build (`-fno-tree-vectorize`, 0.656 s) achieved 2.4 flops per cycle, about 5 instructions per cycle, so this core executes more than 2 scalar floating-point operations per cycle. This is consistent with the hardware: a Zen 5 core has four floating-point math pipes, so the assumption of 2 flops per cycle was below what the core allows. Second, the default build is vectorised; its `time_step` contains packed SSE2 instructions (`addpd`, `subpd`, `mulpd`, two points per iteration; the scalar build has none, and the section "Checks on the binaries" describes the kind of vectorisation), and removing them made the run 1.37 times slower. The prediction of 840 ms corrected for throughput gives about 656 ms, and vectorisation then gives about 478 ms, which matches the measurement. The two corrections are calibrations of the model, and the 2.4 flops per cycle was calculated from the measured time, so the throughput figure is not an independent confirmation. The clock of about 5.05 GHz was logged during the default-build runs; the scalar build was run unpinned and its clock speed was assumed to equal that figure.

### Explicit to Backward Euler ratio (1.32 measured, 2.8 predicted)

The predicted ratio of explicit to Backward Euler run time was 2.8 (840 ms against 300 ms). The measured ratio in the default (vectorised) Release build was 1.32 (0.478 s against 0.362 s), and 1.77 in the build with `-fno-tree-vectorize` (0.656 s against 0.371 s). Replacing the predicted times with measured ones one at a time divides the gap into three factors:

| Step | Change | Ratio after | Factor |
|---|---|---|---|
| Start | Prediction | 2.8 | |
| A | Explicit time replaced by the scalar build time (656 ms) | 2.19 | 1.28 |
| B | Backward Euler time replaced by the scalar build time (371 ms) | 1.77 | 1.24 |
| C | Both replaced by the default build times (478 ms and 362 ms) | 1.32 | 1.34 |

The product of the three factors is 2.12, which equals 2.8 divided by 1.32. Factor A is the underestimated explicit throughput (2.4 flops per cycle measured against 2 assumed). Factor C is vectorisation, which affects the explicit scheme far more than Backward Euler. Factor B is an error in the Backward Euler estimate and works in the opposite direction to the other two: the measured cost of the Thomas solve was about 50 cycles per matrix row, against about 41 in the model, so Backward Euler was slower than predicted and the ratio fell. The cause of factor B was not tested. Possible causes are the latency of the two divisions on each row's dependency chain, the vector allocations and copies made in every step, and the recomputation of the factorisation in every step. The ratio of 1.32 was stable between two separate runs (1.34 and 1.32), and the spread within a run was below 1% for both schemes.

### Backward Euler and Crank-Nicolson per-step cost (19.8 µs against 20.0 µs)

A Backward Euler step cost 19.7 to 19.8 µs and a Crank-Nicolson step cost 20.0 to 20.9 µs (unpinned and pinned runs), a difference of 1% to 6%, although Crank-Nicolson performs 1.5 times the flops per step. Flop count is therefore a poor predictor of implicit step cost: the work that both schemes share, the Thomas solve and the per-step vector allocations and copies, dominates, and the extra right-hand-side loop in Crank-Nicolson adds about 1 µs. The data does not distinguish the dependency chain from the allocations as the dominant cost, and this was not tested. For smooth data such as the single sine mode used here, Crank-Nicolson gives second-order accuracy at nearly the cost of first-order Backward Euler. This conclusion was not tested on non-smooth initial data, where Crank-Nicolson can oscillate at large time steps.

## Checks on the binaries

These were read from `objdump -d -C` of `build/release/Bench` and `build/release-novec/Bench` (g++ 13.3.0, the binaries that produced the tables), and from the `-fopt-info-vec-optimized` report for each source file compiled with the Release flags.

### Explicit scheme

`advance_state` stores the address of `time_step` in a function pointer and calls it once per step through that pointer, so `time_step` is not inlined into the step loop in either binary. Each call updates 1,998 points, so the call itself is probably a small part of the cost, but this was not measured. The compiler report calls the vectorisation in `time_step.cpp:15` "basic block part vectorized", which is SLP vectorisation of two points inside one loop iteration, not vectorisation of the loop. The packed code loads the neighbours with scalar loads and builds the vectors with `unpcklpd` shuffles, so part of the packed work goes on shuffling. This fits the speed-up of 1.37 times rather than the 2 times a fully packed SSE2 loop would give. The section "Comparison with Devito" below tests why GCC did not vectorise the whole loop: an out-of-place version of the step is loop-vectorised under the same flags, and runs 1.96 times faster than the scalar build.

### Implicit schemes

The default build has 12 packed add, subtract, multiply or divide instructions in total. Five are in `time_step`, four are in the right-hand-side loop of `crank_nicolson` (`crank_nicolson.cpp:19`, vectorised with a runtime aliasing check), and three are in `exact_soln` and `l2_error`, which are outside the timed region. There are none in `backward_euler` or `solve_tridiagonal`, and `solve_tridiagonal` is the same scalar code in both builds. So `-fno-tree-vectorize` can only change the implicit times through the Crank-Nicolson right-hand-side loop and the vector copy loops, which is consistent with the small slowdowns (2.5% for Backward Euler, 4.5% for Crank-Nicolson). That the Crank-Nicolson slowdown comes from its right-hand-side loop was not tested.

`solve_tridiagonal` contains one `divsd` in the forward sweep and one in the back substitution, two per row, which matches the two divisions per row named in the explanation of factor B. In the forward sweep the pivot is stored to memory and loaded again on the next row, so the dependency chain passes through memory as well as the divide. In the back substitution the chain (multiply, subtract, divide) stays in registers. Backward Euler and Crank-Nicolson each make four vector allocations in their own function (three for the matrix and one for the right-hand side) and two more inside `solve_tridiagonal`, six per step in both schemes, and both redo the whole elimination every step because the matrix is rebuilt every step. This is the same work in both schemes, so it is consistent with their near-equal step cost. It does not separate the dependency chain from the allocations as the dominant cost, because the instruction counts say nothing about how long each part takes.

### Limits of these checks

The instruction counts are static: they show which instructions are in the binary, not how often or how long each one ran. No profiler or hardware counters were used.

## Comparison with Devito

[Devito](https://www.devitoproject.org/) (version 4.8.23) generates C code from a symbolic description of the PDE and compiles it at run time. Three programs are used in this section:

| Program | What it does |
|---|---|
| `scripts/heat_devito.py` | The explicit scheme written in Devito. Checks it against the exact solution and against `Main`. |
| `scripts/heat_devito_bench.py` | Times the Devito step at fixed step counts. |
| `BenchLayout` (`src/bench/bench_layout.cpp`) | Times the C++ `time_step` (in place) against `step_out_of_place`, the same arithmetic written from one buffer into another. |

All runs in this section were made on the same day, with g++ 13.3.0 and Python 3.12.3. Single-threaded runs were pinned to CPU 0 (a Zen 5 core) with `taskset -c 0`. OpenMP runs were pinned to CPUs 0 to 3, the four Zen 5 cores, with `OMP_PROC_BIND=close`. Times are the median of 5 runs after one warm-up run (3 runs for OpenMP), in nanoseconds per point update: the time divided by `(N - 1) * steps`.

### Same problem, same answer

`scripts/heat_devito.py` uses the settings of the README convergence table: `L = 1`, `alpha = 1`, `T = 0.1`, mode 1, `r_req = 0.4`, the same step rule (`n = ceil(T / dt_req)`, `dt = T / n`) and the same ends held at 0. It also runs `Main` on each grid and compares the two numerical solutions point by point.

| N | time steps | max error | ratio | L2 error | max abs(Devito - C++) |
|---|---|---|---|---|---|
| 10 | 25 | 4.2941e-03 | - | 3.0364e-03 | 2.8e-16 |
| 20 | 100 | 1.0625e-03 | 4.041 | 7.5131e-04 | 8.3e-16 |
| 40 | 400 | 2.6495e-04 | 4.010 | 1.8735e-04 | 3.2e-15 |
| 80 | 1,600 | 6.6195e-05 | 4.003 | 4.6807e-05 | 1.2e-14 |
| 160 | 6,400 | 1.6546e-05 | 4.001 | 1.1700e-05 | 5.0e-14 |
| 320 | 25,600 | 4.1364e-06 | 4.000 | 2.9249e-06 | 2.0e-13 |
| 640 | 102,400 | 1.0341e-06 | 4.000 | 7.3121e-07 | 8.0e-13 |

Every max and L2 error equals the README table to all printed digits, and the ratio settles at 4. The two solutions are not bit for bit equal. Devito evaluates the update as `dt*(r0*u[x] + r1*u[x-1] - 2.0*r1*u[x] + r1*u[x+1])`, with `r0 = 1/dt` and `r1 = 1/dx^2`, not as `u + r*(...)`, so the two codes round differently. The difference grows by about 4 times per row, as the step count does, which fits rounding error added once per step.

### Generated code

`./scripts/heat_devito.py --print-code` prints the generated C. Its space loop writes the new time level from the old one, `u[t1][x + 2] = ... u[t0][x + 1] ... u[t0][x + 3]`: the two time levels are separate rows of one `restrict` array, so the update is out of place. Devito compiles with `-march=native -O3 -ffast-math` (plus `-g`, `-fPIC` and warning flags), where the C++ Release build uses `-O3` alone.

In the disassembly of the compiled kernel the main loop uses AVX-512 (`zmm` registers, 8 doubles per iteration). Per iteration it has one packed add, two packed multiplies and two packed fused multiply-adds, takes the three neighbours straight from memory with unaligned packed loads, and has no shuffles. The add of the two outer neighbours comes first, a regrouping that `-ffast-math` allows.

The flags and the loop structure were separated with `-fopt-info-vec-optimized` on g++ 13.3.0:

| Code | `-O3` | `-O3 -march=native` | `-O3 -march=native -ffast-math` |
|---|---|---|---|
| Devito's generated C | loop vectorised, 16-byte vectors | not checked | loop vectorised, 64-byte vectors |
| `time_step` (in place) | basic block part vectorised, 16-byte | basic block part vectorised, 64-byte | basic block part vectorised, 64-byte |
| `step_out_of_place` | loop vectorised, 16-byte vectors | loop vectorised, 64-byte vectors | loop vectorised, 64-byte vectors |

Under every set of flags, the in-place loop gets only SLP vectorisation and the out-of-place loop is vectorised as a loop. So it is the out-of-place layout, not Devito's flags, that lets GCC vectorise the loop. Writing the step out of place removes both the carried `prev` and the in-place write; the two causes were not separated.

### Single-threaded time

`BenchLayout` in the three Release presets (`release`, `release-novec`, `release-native`):

| N | steps | `-O3` in place | `-O3` out of place | scalar in place | scalar out of place | native in place | native out of place |
|---|---|---|---|---|---|---|---|
| 2,000 | 500,000 | 0.299 | 0.203 | 0.398 | 0.398 | 0.200 | 0.162 |
| 20,000 | 50,000 | 0.298 | 0.201 | 0.398 | 0.398 | 0.201 | 0.217 |
| 100,000 | 10,000 | 0.298 | 0.203 | 0.398 | 0.400 | 0.201 | 0.213 |
| 1,000,000 | 1,000 | 0.301 | 0.243 | 0.400 | 0.416 | 0.204 | 0.222 |

"Scalar" is `release-novec` (`-fno-tree-vectorize`) and "native" is `release-native` (`-march=native`). The two versions gave identical results (largest difference 0) in every build. The in-place `-O3` figure at `N = 2,000` agrees with `Bench` (0.478 s over 800,001 steps of 1,999 points is 0.299 ns).

- **Vectorisation explains the shortfall from 2 times.** In the scalar build the two versions run at the same speed, so the layout costs nothing by itself. At `-O3` the out-of-place loop is 1.96 times faster than scalar (0.398 against 0.203), which is the factor of 2 a fully packed SSE2 loop should give. The in-place loop is 1.33 times faster (0.398 against 0.299; `Bench` gave 1.37).
- **`N = 1,000,000` out of place.** The two buffers total 16 MB, far more than the 1 MiB L2 cache of a core, which probably explains why this row is slower. The in-place loop uses one 8 MB buffer and keeps its speed. Neither explanation was tested.
- **`-march=native` out of place is sensitive to where the buffers sit.** It is the fastest version at `N = 2,000` but slower than in place at larger `N`. Three repeat runs agreed to within 0.01 ns. At larger `N` both buffers of `BenchLayout` start 16 bytes into a 4 KiB page (printed in a one-off check). A one-off test, not kept in the repo, ran `step_out_of_place` at `N = 100,000` on buffers placed with `aligned_alloc`:

| Buffer placement | `-O3 -march=native` | `-O3` |
|---|---|---|
| Both 16 bytes into a page (as in `BenchLayout`) | 0.215 | 0.205 |
| Both at the start of a page | 0.186 | 0.204 |
| Both 16 bytes into a page, output 2 KiB further in | 0.179 | 0.205 |
| Both at a 64-byte boundary, output 2 KiB further into its page | 0.165 | 0.205 |
| Input 16 bytes in, output at a 64-byte boundary 2 KiB further in | 0.171 | 0.205 |

With 64-byte vectors, both the alignment and whether the two buffers share a page offset matter; with 16-byte vectors neither does. The likely mechanisms are loads and stores that cross a cache line (a 64-byte access that starts 16 bytes into a line always spans two lines) and 4K aliasing between stores to one buffer and loads from the other. Neither was confirmed with hardware counters.

Devito, from `scripts/heat_devito_bench.py` (wall time around `op.apply`, from a later call, never the first, which also compiles):

| N | steps | Devito | C++ native out of place (`BenchLayout`) | C++ native out of place, best placement |
|---|---|---|---|---|
| 2,000 | 500,000 | 0.201 | 0.162 | not measured |
| 20,000 | 50,000 | 0.212 | 0.217 | not measured |
| 100,000 | 10,000 | 0.178 | 0.213 | 0.165 |
| 1,000,000 | 1,000 | 0.213 | 0.222 | not measured |

Devito allocates the array at the start of a page. At `N = 100,000` its second time level starts 800,040 bytes later, which is 1,320 bytes into a page, so its two buffers do not share a page offset. This fits Devito being faster than `BenchLayout` there and close to the best C++ placement. At `N = 2,000` Devito is about 25% slower. Its kernel times each step with two `gettimeofday` calls, and the script's own kernel timer reads 0.190 ns, so about 5% of the wall time is spent outside the kernel. The rest of the gap was not tested.

### Threads (OpenMP)

With `DEVITO_LANGUAGE=openmp`, Devito opens a parallel region in every time step and puts `#pragma omp for schedule(static,1)` on the space loop. It emits no `omp simd`. Devito's parallelisation pass gives every affine loop a chunk size of 1 (`_make_partree` in `devito/passes/iet/parpragma.py`). In 2D and 3D the parallel loop is an outer loop, so one chunk is a whole row or plane. In 1D one chunk is one point, so the threads take points in turn. Devito's loop blocking (`opt=('advanced', {'blockinner': True})`) left the 1D code unchanged.

| N | steps | 1 thread | 2 threads | 4 threads |
|---|---|---|---|---|
| 2,000 | 100,000 | 0.475 | 0.654 | 2.570 |
| 20,000 | 20,000 | 0.418 | 1.051 | 2.881 |
| 100,000 | 5,000 | 0.416 | 1.122 | 2.877 |
| 1,000,000 | 1,000 | 0.426 | 1.029 | 2.676 |

Even on one thread the OpenMP build is 2.3 times slower than the plain C build (0.416 against 0.178 at `N = 100,000`), because the loop is no longer vectorised: the arithmetic in the compiled kernel is scalar (`vfmadd...sd`). Each added thread makes it slower at every `N`, including `N = 1,000,000`, where every thread would have 250,000 points of work. With a chunk size of 1, neighbouring points in the same cache line are written by different threads, so the line probably moves between cores on most stores (false sharing). This was not confirmed with hardware counters. So these runs say nothing about how well a 1D stencil scales with sensibly sized chunks; they show that Devito's default OpenMP schedule does not suit a 1D grid.

## Not tested

- The clock speed of the no-vectorisation build (assumed equal to the logged 5.05 GHz).
- The cause of factor B (the Backward Euler cost per row): dependency chain against allocations.
- Which of the two, the carried `prev` or the in-place write, blocks loop vectorisation of `time_step` on its own. They cannot be separated in this loop, because an in-place update needs the carried value.
- Behaviour on non-smooth initial data.
- The exact per-instruction scalar floating-point limit of the core (instruction tables were not consulted).
- The wall-clock comparison with each scheme at its own best `N`.
- Devito comparison: why the AVX-512 out-of-place loop at `N = 2,000` (0.162) is only 1.25 times faster than the SSE2 one (0.203), with vectors 4 times as wide.
- Devito comparison: the cause of the slower out-of-place `-O3` row at `N = 1,000,000`.
- Devito comparison: the mechanism of the buffer-placement effect (lines crossed against 4K aliasing).
- Devito comparison: the source of Devito's extra time at `N = 2,000`.
- Devito comparison: false sharing as the cause of Devito's OpenMP slowdown.
- Devito comparison: scaling of a 1D OpenMP loop with contiguous chunks.
