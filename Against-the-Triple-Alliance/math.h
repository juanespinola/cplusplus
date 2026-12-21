#pragma once
#include <cmath>

struct Vec2 
{
    float x;
    float y;
};

// distancia entre 2 obj
inline float DistanceSq(Vec2 a, Vec2 b)
{
    // delta x, donde delta es la dif entre obj a y obj b 
    // en su coordenada x
    float dx = b.x - a.x;
    float dy = b.y - b.y;
    return dx * dx + dy * dy;
}

inline float DistanceAB(Vec2 a, Vec2 b)
{
    return std::sqrt(DistanceSq(a, b));
}

inline bool IsWithinRadius(Vec2 a, Vec2 b, float radius) {
    return DistanceSq(a, b) <= radius * radius;
}

