#pragma once

#include <vector>

class Grid {
private:
    int width;
    int height;
    float dt;
    float w; // how long is a cell
    float rho; // the density of the whole system

    // Returns the 1D index of the 2D cell coordinate
    int IX(int x, int y) const {
        // Simple bounds checking can be added here
        return x * width + y;
    }

public:
    // Added default vector initialization so they don't segfault!
    std::vector<float> smoke_density;
    std::vector<float> prev_smoke_density;

    std::vector<float> vel_X; 
    std::vector<float> vel_Y; 

    std::vector<float> prev_vel_X;
    std::vector<float> prev_vel_Y;

    std::vector<float> div;

    std::vector<float> pressure;

    std::vector<bool> IsSolid;

    // Constructor - allocates memory for the vectors based on grid size
    Grid(int width, int height, float dt);

    void add_density(int x, int y, float amount);
    void add_velocity(int x, int y, float X_amount, float Y_amount);

    void calc_div(); // calculates the div of each cell
    void update_pressure();
    int boundary_check( int a );


    // Useful getters for the rendering later
    int getWidth() const { return width; }
    int getHeight() const { return height; }
};
