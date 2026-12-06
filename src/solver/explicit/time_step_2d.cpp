#include "core/field2d.hpp"

namespace heat{
    void time_step_2d(const Field2D& current, Field2D& next, double rx, double ry){
        double a = current.get_at_pos(0,0);
        double b = next.get_at_pos(0,0);
        double c = rx;
        double d = ry;
    }
}
