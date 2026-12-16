#pragma once
#include "core/field2d.hpp"

namespace heat{
    void time_step_2d(const Field2D& current, Field2D& next, double rx, double ry);
    void time_step_2d_column_order(const Field2D& current, Field2D& next, double rx, double ry);
}//namespace heat
