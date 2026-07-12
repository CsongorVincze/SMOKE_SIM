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
    
    div.resize(size, 0.0f);
}

void Grid::add_density(int x, int y, float amount) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        smoke_density[IX(x, y)] += amount;
    }
}

void Grid::add_velocity(int x, int y, float X_amount, float Y_amount){
    if( x >= 0 && x < width && y >= 0 && y < height ){
        vel_X[IX(x, y)] += X_amount;
        vel_Y[IX(x, y)] += Y_amount;
    }
}

//we label the boundaries counterclockwise
int Grid::boundary_check(int a){
    if( a % width == 0 ){
        return 1;
    }
    if( a > width * (height - 1) - 1 ){
        return 2;
    }
    if( a % width == width - 1 ){
        return 3;
    }
    if( a < width ){
        return 4;
    }
    return 0;
}

void Grid::calc_div(){
    // Clear divergence before recalculating!
    std::fill(div.begin(), div.end(), 0.0f);
    
    for(int x = 0; x < width; ++x){
        for(int y = 0; y < height; ++y){
            int i = IX(x, y);
            
            // In a MAC grid, vel_X[x, y] is the LEFT face, vel_X[x+1, y] is the RIGHT face.
            // Outflow (positive) is leaving the cell. Inflow (negative) is entering the cell.
            float vx_left  = vel_X[i];
            float vx_right = (x + 1 < width) ? vel_X[IX(x + 1, y)] : 0.0f;
            
            // vel_Y[x, y] is the BOTTOM face, vel_Y[x, y+1] is the TOP face.
            float vy_bottom = vel_Y[i];
            float vy_top    = (y + 1 < height) ? vel_Y[IX(x, y + 1)] : 0.0f;
            
            div[i] = (vx_right - vx_left) + (vy_top - vy_bottom);
        }
    }
}
