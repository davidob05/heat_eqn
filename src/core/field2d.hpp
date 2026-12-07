#pragma once
#include <vector>
#include <cstddef>


namespace heat{
    class Field2D{
        private:
            int nx;
            int ny;
            double x_length;
            double y_length;
            double _area;
            double _dx;
            double _dy;
            int _flat_size;
            std::vector<double> plane;

        public:
            Field2D(int in_nx, int in_ny,double x_length, double y_length);
            int flat_size() const { return _flat_size; };
            double area() const { return _area; };
            void set_at_pos(std::size_t row, std::size_t col, double val){ plane[row*(nx+1)+col] = val; };
            std::vector<double> get_plane(){return plane; };
            double get_at_pos(std::size_t row, std::size_t col) const { return plane[row*(nx+1)+col]; };
            double dx() const { return _dx; };
            double dy() const { return _dy; };
            double x(std::size_t i) const { return _dx * static_cast<double>(i); };
            double y(std::size_t j) const { return _dy * static_cast<double>(j); };
            std::size_t col_count() const { return nx+1; };
            std::size_t row_count() const { return ny+1; };
    };
}
