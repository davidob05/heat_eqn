#pragma once
#include "core/field2d.hpp"

namespace heat{
    // Advances the rod by one explicit (FTCS) time step, in place.
    // Preconditions, not checked for speed: curr_state.size() >= 2, and r comes from
    // calculate_step_parameters (finite, non-negative).
    // The first and last elements are never modified.
    // The argument is overwritten; pass a copy if the old state is still needed.
    void time_step_2d(const Field2D& current, Field2D& next, double rx, double ry);
}//namespace heat
