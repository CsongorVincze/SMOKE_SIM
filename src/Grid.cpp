#include "Grid.h"
#include <cmath>
#include <algorithm>

Grid::Grid(int width, int height, float dt) : width(width), height(height), dt(dt) {
    int size = width * height;
    
    smoke_density.resize(size, 0.0f);
    prev_smoke_density.resize(size, 0.0f);
    
    vel_X.resize(size, 0.0f);
    vel_Y.resize(size, 0.0f);
    
    prev_vel_X.resize(size, 0.0f);
    prev_vel_Y.resize(size, 0.0f);
}

void Grid::add_density(int x, int y, float amount) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        smoke_density[IX(x, y)] += amount;
    }
}

void Grid::add_velocity(int x, int y, float X_amount, float Y_amount) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        vel_X[IX(x, y)] += X_amount;
        vel_Y[IX(x, y)] += Y_amount;
    }
}
