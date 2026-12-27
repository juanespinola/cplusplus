#pragma once


struct Vec2 
{
    float x;
    float y;
};

struct Bullet 
{
    SDL_Rect rect;
    Vec2 pos;
    Vec2 velocity;
    bool isActive;
};

struct Stats 
{
    float health;
    float stamina;
    float fear;
};

struct Human 
{
    SDL_Rect rect;
    Vec2 pos;
    Stats stats;
    Vec2 velocity;
    bool isActive;
    Vec2 facing;
};