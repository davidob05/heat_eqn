#include "bench/step_out_of_place.hpp"
#include "core/grid.hpp"
#include "core/initialise_rod.hpp"
#include "solver/explicit/time_step.hpp"
#include "verifier/verifier.hpp"
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

namespace {
    struct Size {
        std::size_t n_intervals;
        std::size_t steps;
    };

    template <typename Run>
    double median_seconds(Run run, std::size_t runs){
        run();
        std::vector<double> times(runs, 0.0);
        for(std::size_t k = 0 ; k < runs ; k++){
            auto start = std::chrono::steady_clock::now();
            run();
            auto end = std::chrono::steady_clock::now();
            times[k] = std::chrono::duration<double>(end - start).count();
        }
        std::sort(times.begin(), times.end());
        return times.size() % 2 == 0 ? (times[times.size()/2] + times[times.size()/2 - 1])/2.0 : times[times.size()/2];
    }
}

int main(){
    const double r = 0.4;
    const std::size_t runs = 5;
    const std::vector<Size> sizes = {{2000, 500000}, {20000, 50000}, {100000, 10000}, {1000000, 1000}};

    std::printf("| N | steps | in-place ns/pt | out-of-place ns/pt | in-place / out-of-place | max abs difference |\n");
    std::printf("|---|---|---|---|---|---|\n");

    for(const Size& size : sizes){
        heat::Grid grid(size.n_intervals, 1.0);
        const std::vector<double> rod = heat::initialise_rod(grid, heat::generate_specific_sin(1.0, 1));

        std::vector<double> in_place;
        const double t_in = median_seconds([&]{
            in_place = rod;
            for(std::size_t s = 0 ; s < size.steps ; s++) heat::time_step(in_place, r);
        }, runs);

        std::vector<double> a, b;
        const double* result = nullptr;
        const double t_out = median_seconds([&]{
            a = rod;
            b = rod;
            double* curr = a.data();
            double* next = b.data();
            for(std::size_t s = 0 ; s < size.steps ; s++){
                heat::step_out_of_place(curr, next, rod.size(), r);
                std::swap(curr, next);
            }
            result = curr;
        }, runs);

        const std::vector<double> out_of_place(result, result + rod.size());
        const double updates = static_cast<double>(size.n_intervals - 1)*static_cast<double>(size.steps);
        std::printf("| %zu | %zu | %.3f | %.3f | %.2f | %.1e |\n", size.n_intervals, size.steps,
                    t_in/updates*1e9, t_out/updates*1e9, t_in/t_out, heat::max_error(in_place, out_of_place));
    }
}
