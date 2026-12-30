#pragma once

#include <cmath>

namespace game {

struct alignas(16) Vector {
    float x;
    float y;
    float z;
    float w;
};
static_assert(sizeof(Vector) == 0x10);

inline Vector operator+(const Vector& a, const Vector& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z, 0};
}

inline Vector operator-(const Vector& a, const Vector& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z, 0};
}

inline Vector operator-(const Vector& v) {
    return {-v.x, -v.y, -v.z, 0};
}

inline Vector operator*(const Vector& v, float scale) {
    return {v.x * scale, v.y * scale, v.z * scale, 0};
}

inline float Dot(const Vector& a, const Vector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float Length(const Vector& v) {
    return std::sqrt(Dot(v, v));
}

} // namespace game
