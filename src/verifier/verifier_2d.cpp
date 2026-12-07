#include "verifier_2d.hpp"
#include "verifier.hpp"
#include <cmath>

namespace heat{
    double exact_soln_2d(double x, double y, double t, double alpha){
        return x + y + t + alpha;
    }
}
