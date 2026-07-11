#include <vector>
#include <cmath>

class Grid{
private:

    int width;
    int height;
    float dt;

    //returns the stored index of the asked cell
    int IX(int x, int y) const {
        return x * width + y;
    }

    std::vector<float> smoke_density;

    std::vector<float> prev_smoke_density;

    std::vector<float> vel_X; // ez a jobb oldali hatarnal levo sebesseg
    std::vector<float> vel_Y; // ez a bal oldali hatarnal levo sebesseg

    std::vector<float> prev_vel_X;
    std::vector<float> prev_vel_Y;

public:

    Grid(int width, int height, float dt) : width(width), height(height), dt(dt){};

    void add_density(int x, int y, float amount);
    void add_velocity(int x, int y, float X_amount, float Y_amount);
    
};