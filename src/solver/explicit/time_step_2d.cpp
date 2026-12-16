#include "core/field2d.hpp"

namespace heat{
    void time_step_2d(const Field2D& current, Field2D& next, double rx, double ry){
        for (std::size_t i = 1 ; i < current.row_count() - 1 ; i++){
            for (std::size_t j = 1 ; j < current.col_count() - 1 ; j++){
                next.set_at_pos(i,j,
                    current.get_at_pos(i,j) + 
                    ry*(current.get_at_pos(i-1,j) - 2.0*current.get_at_pos(i,j) + current.get_at_pos(i+1,j)) + 
                    rx*(current.get_at_pos(i,j-1) - 2.0*current.get_at_pos(i,j) + current.get_at_pos(i,j+1))
                );
            }
        }
    }

    void time_step_2d_column_order(const Field2D& current, Field2D& next, double rx, double ry){
        for (std::size_t j = 1 ; j < current.col_count() - 1 ; j++){
            for (std::size_t i = 1 ; i < current.row_count() - 1 ; i++){
                next.set_at_pos(i,j,
                    current.get_at_pos(i,j) +
                    ry*(current.get_at_pos(i-1,j) - 2.0*current.get_at_pos(i,j) + current.get_at_pos(i+1,j)) +
                    rx*(current.get_at_pos(i,j-1) - 2.0*current.get_at_pos(i,j) + current.get_at_pos(i,j+1))
                );
            }
        }
    }
}
