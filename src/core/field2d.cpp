#include "field2d.hpp"
#include <stdexcept>

namespace heat{
    Field2D::Field2D(int in_rows, int in_cols, double in_x_length, double in_y_length) : 
    rows(in_rows), 
    cols(in_cols),
    x_length(in_x_length),
    y_length(in_y_length)
    
    {
        if ( in_rows < 1 || in_cols < 1 ){
            throw std::invalid_argument("rows, cols must be greater than or equal to 1.");
        }

        if (in_x_length <= 0 || in_y_length <=0 ){
            throw std::invalid_argument("x_length, y_length must be greater than 0");
        }
        
        plane.assign(static_cast<std::size_t>(rows)*static_cast<std::size_t>(cols),0.0);
        _area = x_length*y_length;
        _flat_size = rows*cols;
    }
}
