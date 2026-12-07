#include <catch2/catch_test_macros.hpp>
#include "verifier/verifier_2d.hpp"
#include <catch2/matchers/catch_matchers_floating_point.hpp>

TEST_CASE("2D exact solution returns expected values for given x, y, alpha, t"){
    CHECK_THAT(heat::exact_soln_2d(0.5,0.5,0.0,1.0),Catch::Matchers::WithinAbs(1.0,1e-15));
    CHECK_THAT(heat::exact_soln_2d(0.5,0.5,0.1,1.0),Catch::Matchers::WithinAbs(0.13891113314280026,1e-14));
    CHECK_THAT(heat::exact_soln_2d(0.25,0.5,0.1,1.0),Catch::Matchers::WithinAbs(0.09822500422758143,1e-14));
}
