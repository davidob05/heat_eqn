#include "field2d.hpp"
#include <stdexcept>

namespace heat{
    Field2D::Field2D(int in_nx, int in_ny, double in_x_length, double in_y_length) : 
    nx(in_nx), 
    ny(in_ny),
    x_length(in_x_length),
    y_length(in_y_length),
    _dx(in_x_length/in_nx),
    _dy(in_y_length/in_ny)
    
    {
        if ( in_nx < 1 || in_ny < 1 ){
            throw std::invalid_argument("rows, cols must be greater than or equal to 1.");
        }

        if (in_x_length <= 0 || in_y_length <=0 ){
            throw std::invalid_argument("x_length, y_length must be greater than 0");
        }
        
        plane.assign((static_cast<std::size_t>(nx)+1)*(static_cast<std::size_t>(ny)+1),0.0);
        _area = x_length*y_length;
        _flat_size = (nx+1)*(ny+1);
    }
}
