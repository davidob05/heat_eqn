#pragma once
#include <cstddef>
#include "core/field2d.hpp"

namespace heat{
    void time_step_2d(const Field2D& current, Field2D& next, double rx, double ry);
}//namespace heat
