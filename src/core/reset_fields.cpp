#include "reset_fields.hpp"
#include "verifier/verifier.hpp"
#include <cmath>
#include <cstddef>

namespace heat{
    namespace {
        void reset_field(Field2D& field){
            const std::size_t last_row = field.row_count() - 1;
            const std::size_t last_col = field.col_count() - 1;
            for (std::size_t i = 0 ; i <= last_row ; i++){
                for (std::size_t j = 0 ; j <= last_col ; j++){
                    const bool boundary = i == 0 || j == 0 || i == last_row || j == last_col;
                    field.set_at_pos(i, j, boundary ? 0.0 : std::sin(pi*field.x(j))*std::sin(pi*field.y(i)));
                }
            }
        }
    }//namespace

    void reset_fields(Field2D& a, Field2D& b){
        reset_field(a);
        reset_field(b);
    }
}//namespace heat
