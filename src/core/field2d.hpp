#pragma once
#include <vector>
#include <cstddef>


namespace heat{
    class Field2D{
        private:
            int rows;
            int cols;
            double x_length;
            double y_length;
            double _area;
            int _flat_size;
            std::vector<double> plane;

        public:
            Field2D(int in_rows, int in_cols,double x_length, double y_length);
            int flat_size() const { return _flat_size; };
            double area() const { return _area; };
            void set_at_pos(std::size_t row, std::size_t col, double val){ plane[row*cols+col] = val; };
            std::vector<double> get_plane(){return plane; };
            double get_at_pos(std::size_t row, std::size_t col) const { return plane[row*cols+col]; };
    };
}
