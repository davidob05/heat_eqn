#include "step_out_of_place.hpp"
#include <cstddef>

namespace heat{
    void step_out_of_place(const double* __restrict curr, double* __restrict next, std::size_t size, double r){
        for(std::size_t i = 1 ; i < size - 1 ; i++){
            next[i] = curr[i] + r*(curr[i-1] - 2.0*curr[i] + curr[i+1]);
        }
    }
} // namespace heat
