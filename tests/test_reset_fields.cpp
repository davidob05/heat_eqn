#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cmath>
#include <cstddef>

#include "core/field2d.hpp"
#include "core/reset_fields.hpp"

namespace {
    void fill(heat::Field2D& field, double value){
        for (std::size_t i = 0 ; i < field.row_count() ; i++){
            for (std::size_t j = 0 ; j < field.col_count() ; j++){
                field.set_at_pos(i, j, value);
            }
        }
    }

    bool on_boundary(const heat::Field2D& field, std::size_t i, std::size_t j){
        return i == 0 || j == 0 || i == field.row_count() - 1 || j == field.col_count() - 1;
    }
}//namespace

TEST_CASE("reset_fields gives exactly zero boundaries and a positive normal interior in both fields"){
    // 32: a power of 2, so the grid spacing is exact. 127: the benchmark's aliasing size, not a power of 2.
    // 49: the smallest N whose last grid coordinate N * (1.0 / N) lands one rounding step below 1.0.
    const int n = GENERATE(32, 49, 127);
    CAPTURE(n);

    heat::Field2D a(n, n, 1.0, 1.0);
    heat::Field2D b(n, n, 1.0, 1.0);
    // Non-zero everywhere beforehand, so reset_fields has to write the boundary itself.
    fill(a, 7.0);
    fill(b, -3.0);

    heat::reset_fields(a, b);

    for (const heat::Field2D* field : {&a, &b}){
        std::size_t nonzero_boundary = 0;
        std::size_t bad_interior = 0;
        for (std::size_t i = 0 ; i < field->row_count() ; i++){
            for (std::size_t j = 0 ; j < field->col_count() ; j++){
                const double v = field->get_at_pos(i, j);
                if (on_boundary(*field, i, j)){
                    if (!(v == 0.0)) { nonzero_boundary++; }
                }
                else if (!(std::fpclassify(v) == FP_NORMAL && v > 0.0)) { bad_interior++; }
            }
        }
        CHECK(nonzero_boundary == 0);
        CHECK(bad_interior == 0);
    }
    CHECK(a.get_plane() == b.get_plane());
}
