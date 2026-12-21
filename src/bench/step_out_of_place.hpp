#pragma once
#include <cstddef>

namespace heat{
    // One explicit (FTCS) step written out of place, for comparison with time_step in BenchLayout.
    // Reads `curr`, writes points 1 to size - 2 of `next`; the end points of `next` are not touched.
    // The two buffers must not overlap. Same arithmetic, in the same order, as time_step.
    void step_out_of_place(const double* __restrict curr, double* __restrict next, std::size_t size, double r);
}//namespace heat
