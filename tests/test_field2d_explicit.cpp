#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <stdexcept>

#include "core/field2d.hpp"
#include "solver/explicit/time_step_2d.hpp"

TEST_CASE("Stepping in time gives expected values"){
    heat::Field2D field(2,2,3.0,3.0);
    field.set_at_pos(1,1,1.0);
    heat::Field2D copy = field;
    heat::time_step_2d(copy, field, 0.1,0.1);
    CHECK_THAT(field.get_at_pos(1,1),Catch::Matchers::WithinAbs(0.6,1e-12));
    CHECK(field.get_at_pos(0,0)==0);
    CHECK(field.get_at_pos(0,1)==0);
    CHECK(field.get_at_pos(0,2)==0);
    CHECK(field.get_at_pos(1,0)==0);
    CHECK(field.get_at_pos(1,2)==0);
    CHECK(field.get_at_pos(2,0)==0);
    CHECK(field.get_at_pos(2,1)==0);
    CHECK(field.get_at_pos(2,2)==0);
    CHECK(copy.get_at_pos(1,1)==1.0);
    CHECK(copy.get_at_pos(0,0)==0);
    CHECK(copy.get_at_pos(0,1)==0);
    CHECK(copy.get_at_pos(0,2)==0);
    CHECK(copy.get_at_pos(1,0)==0);
    CHECK(copy.get_at_pos(1,2)==0);
    CHECK(copy.get_at_pos(2,0)==0);
    CHECK(copy.get_at_pos(2,1)==0);
    CHECK(copy.get_at_pos(2,2)==0);
}

TEST_CASE("Stepping in time gives expected values with a non-square field"){
    heat::Field2D field(4,2,5.0,3.0);
    field.set_at_pos(1,1,1.0);
    field.set_at_pos(1,2,2.0);
    field.set_at_pos(1,3,3.0);

    heat::Field2D copy = field;
    heat::time_step_2d(copy, field, 0.1,0.3);
    CHECK_THAT(field.get_at_pos(1,1),Catch::Matchers::WithinAbs(0.4,1e-12));
    CHECK_THAT(field.get_at_pos(1,2),Catch::Matchers::WithinAbs(0.8,1e-12));
    CHECK_THAT(field.get_at_pos(1,3),Catch::Matchers::WithinAbs(0.8,1e-12));
}
