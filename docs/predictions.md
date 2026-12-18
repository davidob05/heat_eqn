# Predictions

## Setup

| Item | Value |
|---|---|
| Target error | 1e-5, the max `abs(numeric - exact)` over the grid at `t = T` |
| `N` (`--n-intervals`) | 2000, so `dx = 5e-4` and `dx^2 = 2.5e-7` |
| `L`, `alpha`, `T`, `mode` | 1, 1, 0.1, 1 |

The step count is `n = ceil(T / dt_req)`, so each scheme is given an `r_req` that produces the predicted `n`. All three schemes share `N = 2000`, so this compares them at a fixed grid, not at each scheme's own best `N`.

## Predictions

| Scheme | dt | steps `n` | `r = dt/dx^2` | predicted final max error | 
|---|---|---|---|---|
| Explicit (FTCS) | 1.25e-7 | 800,000 | 0.5 | 1.5e-7 | 
| Backward Euler | 5.47e-6 | about 18,290 (give or take 10) | about 21.9 | 1.0e-5 | 
| Crank-Nicolson | 1.818e-3 | 55 | about 7273 | 9.8e-6 | 

## How the numbers were derived

### Error model

With `lambda = pi^2` (`L = 1`, `mode = 1`) and `a = dt * lambda`, the sine mode stays a sine mode. The numerical solution is the exact one times a factor, and the error at `x = 0.5` (a grid point at `N = 2000`) is `u_exact * (factor - 1)`, with `u_exact = exp(-pi^2 * 0.1) = 0.3727`.

- **Space error (all schemes).** The discrete eigenvalue is `lambda * (1 - lambda * dx^2 / 12)`, so the numeric solution decays slowly. The error is `+0.3727 * (lambda^2 * T / 12) * dx^2 = +0.3025 * dx^2`. At `dx^2 = 2.5e-7` that is **+7.6e-8**, which is 130 times below the target, so the time error decides everything. The `0.3025` coefficient reproduces the Crank Nicolson `N = 100` figure of 3.025e-5 error from running`Main`.
- **Backward Euler time error.** `ln(factor) = n * (a^2/2 - a^3/3 + ...)`, so the error is about `+0.3727 * (lambda^2 * T / 2) * dt = +1.815 * dt`. The Backward Euler error of 1.0285e-4, measured by running `Main` at `N = 100`, `r = 0.4`, equals `1.815 * 4e-5 + 3.03e-5`, which checks the coefficient.
- **Crank-Nicolson time error.** `ln(factor) = -n * (a^3/12 + ...)`, so the error is about `-0.3727 * (lambda^3 * T / 12) * dt^2 = -2.986 * dt^2`. The `0.3025` coefficient reproduces the Crank-Nicolson error of 3.025e-5, measured by running `Main` at `N = 100`, `r = 0.4`.
- **Explicit time error.** This is `-1.815 * dt`, so the total is `-(1.815 * r - 0.3025) * dx^2`. At `r = 0.4` this gives `-0.4236 * dx^2`, matching the README's `N = 640` row (1.0341e-6 times 640^2 = 0.4236).

### Solving for dt

- **Backward Euler.** `1.815 * dt + 7.6e-8 = 1e-5` gives `dt = 5.467e-6`, so `n = T / dt = 18,291`.
- **Crank-Nicolson.** `2.986 * dt^2 - 7.6e-8 = 1e-5` gives `dt = 1.837e-3`, so `n = 54.4`. `n` must be an integer, so `n = 55` and `dt = 1.818e-3`. That gives an error of `2.986 * 3.306e-6 - 7.6e-8 = 9.8e-6`. `n = 54` would give 1.017e-5, which misses the target, so 55 is the minimum. Use `r_req` between 7273 and 7407 to get `n = 55`.
- **Explicit.** The explicit scheme cannot take a step as large as accuracy would allow. Stability needs `r <= 0.5`, so `dt <= 0.5 * dx^2 = 1.25e-7` and `n >= 800,000`. At that step the error is `(0.9075 - 0.3025) * 2.5e-7 = 1.5e-7` (numeric below exact). That is 66 times better than the target. The `r = 1/6` zero-error point is not available, because the step is already pinned at the stability limit. `ceil` may round the count to 800,001, which makes no practical difference.

## Predicted run time

Setup: the same fixed `N = 2000` runs as above. Time is the `advance_state` loop only, not startup or CSV output.

### Assumptions

| Item | Value |
|---|---|
| CPU | AMD Ryzen AI 9 365 (10 cores, 32 GB RAM). The code is single-threaded, so one core is used. |
| Build | Release, `-O3`, no `-march`, no `-ffast-math`, so scalar or SSE2 code |
| Throughput | About 5 GHz and 2 flops per cycle, so 10 Gflop/s |
| Explicit | Throughput-bound with no dependency chain, and the 16 KB state fits in L1. Factor x1.05. |
| Backward Euler | The Thomas solve is bound by divide latency (about 13 cycles) along its chain: about 36 cycles per row for 8 flops, so 0.22 flops per cycle. About 2 us per step for allocations. Factor x10. |
| Crank-Nicolson | Same Thomas chain, plus a cheap throughput-bound right-hand side. Factor x7.5. |

### Predicted results

| Scheme | Total flops | Time at 10 Gflop/s | Predicted time |
|---|---|---|---|
| Explicit | 8.0e9 | 800 ms | about 840 ms |
| Backward Euler | 2.93e8 | 29 ms | about 300 ms |
| Crank-Nicolson | 1.32e6 | 0.13 ms | about 1.0 ms |

| Ratio | Flop ratio | Predicted time ratio |
|---|---|---|
| Explicit / Backward Euler | 27 | about 2.8 |
| Backward Euler / Crank-Nicolson | 222 | about 310 |
| Explicit / Crank-Nicolson | 6,060 | about 860 |

Uncertainty: the Backward Euler and Crank-Nicolson times are about +-30%, mainly from the divide latency and the clock speed. The explicit time has a wider range, about 400 to 850 ms, because the compiler at `-O3` may vectorise the stencil loop with SSE2 and roughly halve the time. The explicit to Backward Euler ratio therefore ranges from about 1.3 to 2.8, and it is the least certain prediction in this file.

## Cost to reach a target error at each scheme's own best N

The fixed-N predictions above compare the schemes on one grid. This section lets each scheme choose its own `N` for a target error `eps`, which is the comparison the plan calls "wall-clock time to reach the same accuracy". The cost per step is O(N) for all three schemes, because the Thomas algorithm is linear in the number of rows.

### Assumptions

- One dimension, a single smooth sine mode (`L = 1`, `T = 0.1`, `mode = 1`), and leading-order error formulas only.
- The space error `0.3025 * dx^2` and the time error are treated as adding in magnitude. Settings where they cancel are excluded. These are `r = 1/6` for the explicit scheme and `dt` of about `0.32 * dx` for Crank-Nicolson. They work for this one mode and would not carry over to a general initial condition.
- Explicit: `r = 0.5`, with the net error `0.605 * dx^2` (the time and space errors partly cancel).
- Backward Euler: one third of the error budget goes to space and two thirds to time, which is the optimal split.
- Crank-Nicolson: half of the error budget goes to space and half to time, which is the optimal split when the errors add.

### Scaling

| Scheme | `N` | steps `n` | flops per step | total flops |
|---|---|---|---|---|
| Explicit | 0.778 * eps^(-1/2) | 0.121 * eps^(-1) | 5N | 0.471 * eps^(-3/2) |
| Backward Euler | 0.953 * eps^(-1/2) | 0.272 * eps^(-1) | 8N | 2.08 * eps^(-3/2) |
| Crank-Nicolson | 0.778 * eps^(-1/2) | 0.244 * eps^(-1/2) | 12N | 2.28 * eps^(-1) |

### Predicted totals at `eps = 1e-5`

| Scheme | total flops |
|---|---|
| Explicit | about 1.5e7 |
| Backward Euler | about 6.6e7 |
| Crank-Nicolson | about 2.3e5 |

### Predicted ranking

Crank-Nicolson is cheapest, then explicit, then Backward Euler. Backward Euler and explicit have the same exponent, so the constants decide: explicit does about 4.4 times less work than Backward Euler at every `eps`. Crank-Nicolson does about 65 times less work than explicit and about 290 times less than Backward Euler at `eps = 1e-5`.

This reverses the fixed-N result, where Backward Euler did about 27 times less work than explicit. Backward Euler pays off only when stability, not accuracy, limits the step, and a smooth sine mode is not that case.

The counts are flops only. Divisions in the Thomas algorithm and the per-step vector allocations in the implicit schemes make the real implicit cost higher than the flop ratio suggests, which favours the explicit scheme further against Backward Euler.

## Loop order in the 2D explicit step

Written before any benchmark code for this comparison exists (at commit `592f0a1`). This section compares two orders of the double loop in `time_step_2d`:

- **Row order** is the current code. The outer loop runs over rows `i` and the inner loop over columns `j`. `Field2D` stores the plane row by row (`row * (nx + 1) + col`), so the inner loop reads memory at unit stride.
- **Column order** swaps the loops: the outer loop runs over `j` and the inner loop over `i`. Each inner step then jumps `8 * (N + 1)` bytes, one full row.

The body of the loop, the flags and the accessors are the same in both orders. Only the nesting changes.

### Hardware

From `lscpu`, `getconf PAGESIZE` and `/sys/devices/system/cpu/cpu*/cache`:

```
$ lscpu | grep -E "Model name|L1d|L2|L3"
Model name:                              AMD Ryzen AI 9 365 w/ Radeon 880M
L1d cache:                               480 KiB (10 instances)
L2 cache:                                10 MiB (10 instances)
L3 cache:                                24 MiB (2 instances)
$ getconf PAGESIZE
4096
```

`lscpu` gives totals across all cores. The sizes that one single-threaded run sees are these:

| Item | Value |
|---|---|
| CPU | AMD Ryzen AI 9 365 (Zen 5), 10 cores and 20 threads |
| L1d | 48 KiB per core, 12-way, 64 sets, 64-byte lines |
| L2 | 1 MiB per core, 16-way, 64-byte lines |
| L3 | 16 MiB shared by the 4 Zen 5 cores (CPUs 0-3 and 10-13, up to 5.09 GHz). 8 MiB shared by the 6 Zen 5c cores (CPUs 4-9 and 14-19, up to 3.32 GHz) |
| Page size | 4 KiB. Transparent huge pages are set to `madvise`, so a `std::vector` gets 4 KiB pages unless the code asks for huge pages |
| Data TLB | About 96 entries in the L1 data TLB and about 4096 in the L2 data TLB. These are AMD's published Zen 5 figures and were not measured here. With 4 KiB pages, the L2 data TLB covers about 16 MiB |

The two kinds of core differ by 1.5 times in clock speed and 2 times in L3 size. An unpinned run could land on either. All predictions below assume the run is pinned to CPU 0 (`taskset -c 0`), a Zen 5 core that ran at about 5.05 GHz in the earlier benchmarks.

### Setup

- Square grids with `nx = ny = N`. Each field holds `(N + 1)^2` doubles, and the step reads `current` and writes `next`, so the working set is `16 * (N + 1)^2` bytes.
- Release build (`-O3`, SSE2 only, no FMA), the same as in the earlier benchmarks.
- The result is time per interior point update, in ns: the time divided by `steps * (N - 1)^2`.
- Sizes: `N` = 32, 64, 127, 128, 256, 512, 1024, 2048 and 4096. `N = 127` is there on purpose (see "Cache-set aliasing at N = 127" below).

| `N` | Working set (two fields) | Where it lives (row order) |
|---|---|---|
| 32 | 17 KB | L1 |
| 64 | 68 KB | L2 |
| 127, 128 | 262 KB, 266 KB | L2 |
| 256 | 1.06 MB | Just over L2, so mostly L2 with some L3 |
| 512 | 4.2 MB | L3 |
| 1024 | 16.8 MB | On the L3 edge (L3 is 16 MiB plus the 1 MiB L2, since L3 mostly holds lines evicted from L2) |
| 2048 | 67 MB | DRAM |
| 4096 | 268 MB | DRAM |

### Model

**Compute.** The loop body is `c + ry*(u - 2c + d) + rx*(l - 2c + r)`. With `2.0*c` turned into `c + c` and computed once, that is 7 additions or subtractions and 2 multiplications per point. The 1D runs fit an add-bound model: 4 additions per point on 2 add pipes predicts 2.0 cycles per point, and the scalar build measured 2.07 (see `results_runtime.md`). With 7 additions the 2D step needs about **3.5 cycles per point when scalar**, which is 0.69 ns. The 5 loads and 1 store per point fit easily within 4 loads and 2 stores per cycle.

**Vectorisation.** This was checked with g++ 13.3.0 at `-O3 -DNDEBUG`, using `-fopt-info-vec-optimized` and `-S`, on the current `time_step_2d` and on a scratch column-order copy kept outside the repository. GCC vectorises both inner loops with 16-byte vectors, 2 points per pass. In both, the vector loop runs only after a run-time test that `next` and `current` do not overlap. In column order, the two lanes are rows `i` and `i + 1`. SSE2 has no gather instruction, so GCC builds each vector from two 8-byte loads: `movsd` fills the low half and `movhpd` fills the high half. It splits the store the same way, into `movlpd` and `movhpd`. Counts for one pass of each vectorised inner loop:

| Per pass (2 points) | Row order | Column order |
|---|---|---|
| Loads | 5 `movupd` | 10 single-element (5 `movsd`, 5 `movhpd`) |
| Packed additions or subtractions | 7 | 7 |
| Packed multiplications | 2 | 2 |
| Stores | 1 `movups` | 2 half stores (`movlpd`, `movhpd`) |
| Register copies | 1 | 1 |
| Index and loop control | 3 | 6 |
| Total instructions | 19 | 28 |

The arithmetic is identical. If both loops are limited by the add pipes, each costs `7 / (2 pipes * 2 lanes)` = **1.75 cycles per point** (0.35 ns). Column order also has twice the loads, twice the store operations and 5 high-half merges. The loads alone do not set the limit: 5 per point at about 4 per cycle is 1.25 cycles. Two things could push column order above the add bound, and neither was checked:

- the merge inside `movhpd` may use a floating-point pipe that additions also need;
- instruction issue. At about 8 per cycle (AMD's published figure, not checked), the 28 instructions take 3.5 cycles per pass, 1.75 per point, which is exactly at the add bound with no slack. The 19 instructions of row order take 2.4 cycles per pass, well below it.

Predictions: row order runs at 1.75 to 2.0 cycles per point (0.35 to 0.40 ns), and column order at 1.75 to 2.3 cycles (0.35 to 0.45 ns). While the data is in L1, the ratio is 1.0 to 1.3, centred on 1.1. Compute therefore costs about the same in both orders, so the ratio at larger `N` measures mainly the cache and TLB effects below.

An earlier draft of this section, written before any benchmark ran, assumed the column-order loop would stay scalar for lack of a gather instruction. It predicted a ratio of about 1.9 at small sizes. The compiler output above shows that assumption was wrong.

**Memory, row order.** Each point reads 8 bytes of `current`, writes 8 bytes of `next`, and causes 8 more bytes of read-for-ownership on `next`, so 24 bytes per point. The accesses are sequential, so the prefetchers keep up. L2 and L3 deliver 24 bytes per point in well under the 2 cycles of compute, so the time per point should stay flat until the fields leave L3. From DRAM, 24 bytes per point at an assumed single-core bandwidth of about 30 GB/s gives 0.8 ns per point. The memory type and its real bandwidth were not checked, so treat 30 GB/s as anywhere from 25 to 50 GB/s.

**Memory, column order.** The quantity that matters is the reuse distance. One column sweep touches one cache line per row in each field, so `2 * (N + 1)` lines. The next 7 columns reuse those same lines only if they are still in the cache.

- When `128 * (N + 1)` bytes fit in L1 (48 KiB), 7 of every 8 accesses hit L1. In the absence of aliasing (see below), this holds up to about `N = 256`.
- Above that, every access to a new row misses L1, so there are 2 misses per point. The sweep still fits in L2 for every size up to `N = 4096` (0.5 MB), so these misses hit L2. Only the first touch of each line goes further out.
- Once a row is at least 4 KiB long (`N + 1 >= 512`), every row is on its own page. The column sweep then needs `2 * (N + 1)` TLB entries. That is more than the L1 data TLB (about 96) holds from `N = 256` upward. It fits in the L2 data TLB up to `N = 1024` (2,050 pages). It does not fit at `N = 2048` (4,098 pages) or `N = 4096` (8,194 pages), and from there almost every access to a new row needs a page-table walk, so about 2 walks per point.
- The prefetchers do not cross 4 KiB page boundaries. For `N >= 512`, the first touch of each line in column order is therefore not prefetched. That is a latency cost which row order never pays.
- At `N = 4096`, the cache lines holding page-table entries (one per row, 0.5 MB) plus the data lines of the sweep (0.5 MB) exceed the 1 MiB L2. Reused data lines then start to come from L3.

**Column-order times once L1 reuse is lost.** These were re-derived after the column loop turned out to be vectorised, so they start from about 0.44 ns of compute, not the 0.75 ns of a scalar loop.

- **Traffic:** each point moves 2 lines into L1 and 1 dirty line back out to L2, 192 bytes in all.
- **Transfer time:** at 64 bytes per cycle (AMD's peak L2-to-L1 figure, not measured), that takes 3 cycles. At 32 bytes per cycle (an assumed sustained rate), it takes 6 cycles. That is 0.59 to 1.19 ns, at least as long as the compute (0.35 to 0.55 ns).
- **Extra costs on top of the transfer:**
  - each L1 data TLB miss that hits the L2 data TLB adds 0 to 1 cycle. There is about 1 per point at `N = 256` and about 2 per point from `N = 512`;
  - at `N = 256` the column only just fits in L1, so between none and half of the accesses to a new row miss;
  - the first touch of each line, 0.25 per point, is not prefetched. From L3 it adds 0 to 1.5 cycles (about 50 cycles each, about 16 in flight). From DRAM it adds about 7.5 cycles (about 600 cycles each, about 20 in flight).
- **Combining compute and memory:**
  - the lowest time assumes the memory traffic fully overlaps the arithmetic, so it is the larger of the two;
  - the highest time assumes no overlap, so it is their sum;
  - the central value is the larger of the two plus half the smaller.

At `N = 2048` and `N = 4096` the page walks dominate. There, the lower compute starting point (about 0.3 ns less) is smaller than the rounding of those rows, so they were not re-derived.

**Cache-set aliasing at N = 127.** The L1 set is chosen by address bits 6 to 11, which lie inside the page offset. That makes the mapping fixed and independent of which physical pages the kernel hands out. At `N + 1 = 128` the row stride is exactly 1024 bytes, so a whole column maps to only 4 of the 64 L1 sets: 48 lines of room for the 128 lines each field needs. At `N = 128` the stride is 1032 bytes and a column spreads over all 64 sets. So column order at `N = 127` should miss L1 like the large grids do, while at `N = 128` it fits. Row order should not notice the difference. L2 is indexed by physical address, so with 4 KiB pages it has no such fixed aliasing.

**Loop interchange.** GCC turns on `-floop-interchange` at `-O3`. If it swapped the column-order loops back, the comparison would be void. Checked with g++ 13.3.0 at `-O3 -DNDEBUG` on the scratch column-order copy: `-fopt-info-loop-optimized` reports no interchange, and in the `-S` output the inner loop still steps through rows. Why GCC did not interchange was not tested. Recheck this if the compiler or flags change.

### Predicted results

The ns per point values are at about 5.05 GHz on CPU 0. "Ratio" is column order divided by row order.

| `N` | Row order (ns/point) | Row range | Column order (ns/point) | Column range | Ratio | What drives column order |
|---|---|---|---|---|---|---|
| 32 | 0.45 | 0.35 to 0.55 | 0.50 | 0.40 to 0.65 | 1.1 | Both vectorised, same additions. Short rows and short columns add the same loop overhead to both orders |
| 64 | 0.40 | 0.35 to 0.50 | 0.44 | 0.35 to 0.55 | 1.1 | Both vectorised, same additions. Column order builds its vectors from half loads |
| 127 | 0.40 | 0.35 to 0.50 | 1.1 | 0.6 to 1.7 | 2.8 | L1 set aliasing: 2 L1 misses per point, 192 bytes per point between L2 and L1 |
| 128 | 0.40 | 0.35 to 0.50 | 0.44 | 0.35 to 0.55 | 1.1 | Both vectorised, same additions. The column fits in L1 |
| 256 | 0.40 | 0.35 to 0.50 | 0.60 | 0.35 to 1.3 | 1.5 | The column only just fits in L1, so none to half of the new-row accesses miss. L1 data TLB misses |
| 512 | 0.40 | 0.35 to 0.50 | 1.5 | 0.6 to 2.4 | 3.7 | 2 L1 misses per point, served by L2. L2 data TLB hits. First touches from L3 |
| 1024 | 0.6 | 0.4 to 0.9 | 2.1 | 0.6 to 3.6 | 3.5 | Same as 512, but some of the unprefetched first touches come from DRAM |
| 2048 | 0.8 | 0.5 to 1.0 | 4 | 2 to 8 | 5 | Past the L2 data TLB: about 2 page walks per point |
| 4096 | 0.8 | 0.5 to 1.0 | 6 | 3 to 12 | 7.5 | Page walks, and L2 overflows with page-table lines |

### Main predictions, each one checkable on its own

1. **Row order is flat while the data is in cache.** From `N = 64` to `N = 512`, the row-order time per point stays within 25% of its value at `N = 64`. It rises 1.5 to 2.5 times by `N = 2048`, when the fields reach DRAM.
2. **Column order is not faster than row order.** At every `N`, the ratio is at least 0.95, which allows 5% for run-to-run noise, the same as the expected δ < 0.05.
   - Where the ranges support a firmer bound, the ratio is above 1.15 at `N = 127` and `N = 512`, above 1.5 at `N = 2048` and above 2.5 at `N = 4096`.
   - Each bound is the smallest column time a range allows divided by the largest row time. At 127 and 512 that is 0.59 / 0.50, set by moving 192 bytes per point at 64 bytes per cycle. At 2048 and 4096 it is 2 / 1.0 and 3 / 1.0, lowered by about 0.3 to allow for the lower compute starting point.
   - At `N = 256` (the column may still fit in L1) and `N = 1024` (row order may already be paying DRAM costs), the ranges allow a ratio near 1, so only the 0.95 bound applies there.
3. **For small grids, there is almost no gap.** At `N` = 32, 64 and 128, the ratio is between 1.0 and 1.3, because both orders are vectorised and do the same 7 packed additions per 2 points.
   - A ratio near 1 is the expected result. It says nothing about whether either loop vectorised; check that directly with `-fopt-info-vec-optimized`, which on g++ 13.3 reports both loops as vectorised.
   - In the `release-novec` build, both orders are scalar, with the same 7 additions, 2 multiplications, 5 loads and 1 store per point. Both should be add-bound at about 3.5 cycles per point (0.69 ns), so the ratio there is 1.0 to 1.1.
   - The control now has a narrower job. At these sizes, the difference between the default-build ratio and the `release-novec` ratio is the cost of building column vectors from half loads and splitting the stores. A default ratio above about 1.15, with the `release-novec` ratio still near 1, would mean the merges cost something.
   - At large `N`, the `release-novec` build gives a second measurement of the cache and TLB effects, with compute equal in both orders.
4. **Aliasing at N = 127.** Column order is slower at `N = 127` than at `N = 128` by 1.05 to 5 times, most likely about 2.5 (1.1 / 0.44). The ends of the range are 0.59 / 0.55 and 1.74 / 0.35. Row order at the two sizes differs by less than 10%.
5. **Column order has two steps.** The first, between `N = 256` and `N = 512`, comes from losing L1 reuse: about +0.9 ns, 2.5 times. The second, between `N = 1024` and `N = 2048`, comes from leaving the reach of the L2 data TLB: about +1.9 ns, 1.9 times. The second step is larger in ns per point, and the first is larger as a factor.
6. **The largest ratio is at N = 4096**, at least 5.
7. **Hardware counters** (`perf stat`, AMD events `ls_l1_d_tlb_miss.all` and `ls_l1_d_tlb_miss.all_l2_miss`, per point update):
   - Row order: under 0.01 L1 data TLB misses at every size.
   - Column order: about 2 L1 data TLB misses for `N >= 512`.
   - Column order: almost no L2 data TLB misses up to `N = 1024`, and between 1 and 2 at `N = 2048` and `N = 4096`.
   - At `N = 2048` the sweep needs 4,098 pages against about 4,096 entries, so the miss rate there is the least certain number in this list.

### Uncertainty

The DRAM bandwidth (about 30 GB/s), the L2-to-L1 bandwidth (32 to 64 bytes per cycle), the page-walk cost (about 25 cycles, several in flight at once) and the TLB sizes are assumptions, not measurements. How much of the miss traffic overlaps the arithmetic is not known, which is why each column range runs from the larger of the two up to their sum. So the column-order times for `N >= 1024` could be off by about 2 times either way. Both loops are vectorised and do the same packed additions, so the small-grid ratios depend on one thing: whether the half loads, the `movhpd` merges, the split stores and the 9 extra instructions per pass cost anything beyond the add bound. That is not known in advance, which is why the ratio range there is 1.0 to 1.3 and not 1.0. Prediction 3 separates this cost from the rest using the `release-novec` control.

### Requirements for the benchmark that follow from this

- Pin the run to CPU 0. On a Zen 5c core, every time is about 1.5 times longer, and the L3 edge moves from about `N = 1000` to about `N = 700`.
- Report ns per interior point update, as the median of several runs after a warm-up, with each timed run lasting at least about 0.1 s. `N = 32` is the one exception (see the next item).
- **Prevent denormals.** Denormal arithmetic is much slower than normal arithmetic, and a slowdown from it would look like a cache effect.
  - **Step limit.** At `rx = ry = 1/4`, the mode `sin(pi x) sin(pi y)` is multiplied each step by exactly `g = 1 - 2 sin^2(pi / 2N) = cos(pi / N)`, so `ln g` is about `-pi^2 / (2 N^2)`. At `N = 32`, `ln g = -0.004827`. Falling from amplitude 1 to the smallest normal double, `2.2e-308` (`ln = -708.4`), takes about **146,800 steps**. The interior point next to a corner starts at `sin^2(pi / 32) = 0.0096`, so it gets there about 960 steps sooner, at about 145,800 steps. At `N = 64`, the limit is about 588,000 steps.
  - **Conflict at N = 32.** One step updates `31^2 = 961` points. At the predicted times, 0.1 s takes about 231,000 steps for row order (0.45 ns) and 208,000 for column order (0.50 ns). Even the slow end of the row range, 0.55 ns, needs 189,000 steps, and the fast end, 0.35 ns, needs 297,000. All of these are past 146,800, so every 0.1 s run at `N = 32` would reach denormals. At `N = 64`, 0.1 s is about 63,000 steps, far below the limit of 588,000, so only `N = 32` is affected.
  - **Remedy: at N = 32 only, a timed run is a fixed 100,000 steps from amplitude 1.** At the end of such a run, the peak is about `1e-210` and the corner point about `1e-212`. That leaves about 45,800 steps of margin before the first point leaves the normal range. The run lasts about 43 ms at 0.45 ns (34 to 62 ms across the predicted range). The timer is not the limit: `steady_clock` resolves 1 ns, and two back-to-back calls take 20 to 26 ns (measured on CPU 0), so timer error is below 1e-6 of a 34 ms run. The 0.1 s minimum exists to average out interrupts and other system noise, which were not measured. To make up for the shorter run, take the median of 11 runs at `N = 32` instead of 5.
  - **Why not a larger amplitude.** With `rx = ry = 1/4`, the centre weight `1 - 2rx - 2ry` is 0. Every new value is a weighted average of its neighbours with non-negative weights, so the field never grows. The compiled loop does form `c + c`, though, so the amplitude has to stay below about `9e307`, or `c + c` overflows to inf. Amplitude `1e300` allows about 290,000 steps, and the largest safe amplitude about 293,700. Both cover the central 231,000 but not the 297,000 needed at the fast end of the row-order range, so a larger amplitude could still fail inside the predicted range.
  - **Pass condition.** After each timed run, every interior value of the field must be a normal double: `std::fpclassify(v) == FP_NORMAL`, so not zero, subnormal, inf or NaN. If any value fails, the benchmark stops with an error naming `N`, the loop order and the run, and does not report a time. This is stricter than checking only the largest value, for two reasons. The corner points go subnormal about 960 steps before the peak does. A subnormal value also falls to exactly 0 within about 7,500 more steps, so a run that passed through the subnormal range could end with zeros and no subnormals left. Every interior value of the single sine mode is positive and decays steadily, so if all values are normal at the end of a run, they were normal throughout it.
- Compile both orders with the same flags, in the library, with the same accessor calls, so that only the nesting differs.
