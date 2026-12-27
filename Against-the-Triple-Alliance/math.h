#pragma once
#include <cmath>

// distancia entre 2 obj
inline float DistanceSq(Vec2 a, Vec2 b)
{
    // delta x, donde delta es la dif entre obj a y obj b 
    // en su coordenada x
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return dx * dx + dy * dy;
}

inline float DistanceAB(Vec2 a, Vec2 b)
{
    return std::sqrt(DistanceSq(a, b));
}

// esta dentro del radio de un obj
inline bool IsWithinRadius(Vec2 a, Vec2 b, float radius) {
    return DistanceSq(a, b) <= radius * radius;
}


inline float LengthSq(Vec2 v) {
    return v.x * v.x + v.y * v.y;
}

inline float Length(Vec2 v) {
    return std::sqrt(LengthSq(v));
}

inline Vec2 Normalize(Vec2 v) {
    float lenSq = LengthSq(v);
    if (lenSq <= 0.000001f) { // evita dividir entre 0 o casi 0
        return {0.0f, 0.0f};
    }
    float invLen = 1.0f / std::sqrt(lenSq);
    return {v.x * invLen, v.y * invLen};
}
