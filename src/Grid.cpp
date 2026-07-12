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
    pressure.resize(size, 1.0f); // Initially set all cells to constant pressure
    
    // Set some defaults so math doesn't use garbage values
    w = 1.0f;
    rho = 1.0f;

    IsSolid.resize(size, 0);
    // we make the boundary solid
    for(int x = 0; x < width; ++x){
        for(int y = 0; y < height; ++y){
            if(x == 0 || x == width-1 || y == 0 || y == height-1){
                IsSolid[IX(x,y)] = true;
            }
        }
    }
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



void Grid::calc_div(){
    // Clear divergence before recalculating!
    std::fill(div.begin(), div.end(), 0.0f);
    
    for(int x = 0; x < width; ++x){
        for(int y = 0; y < height; ++y){
            int i = IX(x, y);
            float v_left = vel_X[i];
            float v_right = (x < width - 1) ? vel_X[IX(x + 1, y)] : 0.0f;
            float v_bottom = vel_Y[i];
            float v_top = (y < height - 1) ? vel_Y[IX(x, y + 1)] : 0.0f; //?

            div[i] = -((v_left - v_right) + (v_bottom - v_top));
            
        }
    }

}

void Grid::update_pressure(){
    for(int x = 0; x < width; ++x){
        for(int y = 0; y < height; ++y){
            int i = IX(x, y);

            if( IsSolid[IX(x,y)] == true ){
                pressure[i] = 0;
            }
            else{
                bool flowtop = IsSolid[IX(x, y+1)];
                bool flowbottom = IsSolid[IX(x, y-1)];
                bool flowright = IsSolid[IX(x+1, y)];
                bool flowleft = IsSolid[IX(x-1, y)];

                int flowcount = (int)(flowtop + flowbottom + flowright + flowleft);
                
                float p_top = pressure[IX(x, y+1)] * flowtop;
                float p_bottom = pressure[IX(x, y-1)] *flowbottom;
                float p_right = pressure[IX(x+1, y)] * flowright;
                float p_left = pressure[IX(x-1, y)] * flowleft;
                
                float surr_pressure = p_left + p_right + p_bottom + p_top;
                pressure[i] =  surr_pressure / flowcount + div[i] * w * rho / (flowcount * dt);

            }

        }
    }
}
