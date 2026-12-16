#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <stdexcept>
#include <cmath>
#include <cstddef>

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

TEST_CASE("Column-order step gives bit-identical results to the row-order step"){
    const int nx = 12;
    const int ny = 8;
    const double rx = 0.1;
    const double ry = 0.2;
    const double pi = 3.14159265358979323846;

    heat::Field2D current(nx, ny, 1.0, 1.0);
    for (std::size_t i = 0 ; i < current.row_count() ; i++){
        for (std::size_t j = 0 ; j < current.col_count() ; j++){
            current.set_at_pos(i, j, std::sin(pi*current.x(j))*std::sin(2.0*pi*current.y(i)));
        }
    }

    heat::Field2D next_row_order = current;
    heat::Field2D next_column_order = current;
    heat::time_step_2d(current, next_row_order, rx, ry);
    heat::time_step_2d_column_order(current, next_column_order, rx, ry);

    REQUIRE(next_row_order.get_plane() != current.get_plane());
    CHECK(next_column_order.get_plane() == next_row_order.get_plane());
}
