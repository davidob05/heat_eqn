#include "core/field2d.hpp"
#include "verifier/verifier_2d.hpp"
#include "solver/explicit/time_step_2d.hpp"
#include "solver/scheme.hpp"
#include "verifier/verifier.hpp"

#include <vector>
#include <cmath>
#include <cstddef>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

TEST_CASE("Time step K times gives expected values"){
    std::vector<double> errors{5e-3, 2e-3, 3e-4, 7e-5};
    std::vector<int> N{10,20,40,80};
    std::size_t count = 0;

    for (auto const& n_intervals : N){

        heat::Field2D field(n_intervals,n_intervals,1.0,1.0);
        heat::Field2D next(n_intervals,n_intervals,1.0,1.0);

        auto [n,dt,r_used] = heat::calculate_step_parameters(field.dx(),0.05,1.0,0.2);


        for (std::size_t i = 0 ; i < static_cast<std::size_t>(n_intervals) + 1 ; i++){
            for (std::size_t j = 0 ; j < static_cast<std::size_t>(n_intervals) + 1 ; j++){
                field.set_at_pos(j,i,heat::exact_soln_2d(field.x(i),field.y(j),0.0,1.0));
            }
        }

        heat::Field2D* iter_cur = &field;
        heat::Field2D* iter_next = &next;
        for (std::size_t k = 0 ; k < n ; k++ ){
            heat::time_step_2d(*iter_cur,*iter_next,r_used,r_used);
            std::swap(iter_cur,iter_next);
        }

        heat::Field2D exact(n_intervals,n_intervals,1.0,1.0);

        for (std::size_t i = 0 ; i < static_cast<std::size_t>(n_intervals) + 1 ; i++){
            for (std::size_t j = 0 ; j < static_cast<std::size_t>(n_intervals) + 1 ; j++){
                exact.set_at_pos(j,i,heat::exact_soln_2d(exact.x(i),exact.y(j),static_cast<double>(n)*dt,1.0));
            }
        }

        CHECK_THAT(heat::max_error(iter_cur->get_plane(), exact.get_plane()), Catch::Matchers::WithinAbs(0.0, errors[count]));
        count++;
    }
}
