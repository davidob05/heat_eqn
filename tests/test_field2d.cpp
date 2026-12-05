#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "core/field2d.hpp"

TEST_CASE("Test area and flat_size are as expected"){
    heat::Field2D field(3,4,3.0,4.0);
    CHECK(field.area() == 12.0);
    CHECK(field.flat_size() == 20);
}

TEST_CASE("Test setting and getting the same value returns a expected val"){
    heat::Field2D field(3,4,3.0,4.0);
    field.set_at_pos(1,2,7.5);
    CHECK(field.get_plane()[1*4+2] == 7.5);
    const heat::Field2D& view = field;
    double val = view.get_at_pos(1,2);
    CHECK( val == 7.5);
    CHECK( view.get_at_pos(2,1) == 0.0 );
    CHECK( view.get_at_pos(0,0) == 0.0 );
}

TEST_CASE("Field2d constructor errors throw as expected"){
    CHECK_THROWS_AS(heat::Field2D(-3,4,3.0,4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(0,4,3.0,4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,-4,3.0,4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,0,3.0,4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,4,-3.0,4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,4,3.0,-4.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,4,3.0,0.0),std::invalid_argument);
    CHECK_THROWS_AS(heat::Field2D(3,4,0.0,4.0),std::invalid_argument);
    CHECK_NOTHROW(heat::Field2D(1,1,1.0,1.0));
}

TEST_CASE("rows/cols denotes number of intervals, not nodes"){
    heat::Field2D field(4,2,2.0,3.0);
    CHECK(field.flat_size()==15);
    CHECK(field.dx()==0.5);
    CHECK(field.dy()==1.5);
    CHECK(field.x(1)==0.5);
    CHECK(field.y(1)==1.5);
    CHECK(field.x(4)==2.0);
    CHECK(field.y(2)==3.0);
    field.set_at_pos(1, 3, 7.5);
    CHECK(field.get_plane()[8]==7.5);
}

