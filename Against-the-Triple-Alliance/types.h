#pragma once

struct Position
{
    int x;
    int y;
};


struct Delta
{
    int dx;
    int dy;
};

struct Velocity 
{
    float vx;
    float vy;
};

struct Bullet 
{
    SDL_Rect rect;
    Velocity velocity;
    bool active;
};

struct Enemy 
{
    SDL_Rect rect;
    Velocity velocity;
    bool active;
};