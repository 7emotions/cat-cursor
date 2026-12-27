#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace cat {

struct V2 {
    float x = 0, y = 0;
    V2() = default;
    V2(float x, float y) : x(x), y(y) {}
};

struct V3 {
    float x = 0, y = 0, z = 0;
    V3() = default;
    V3(float x, float y, float z) : x(x), y(y), z(z) {}
    V3 operator+(const V3 &o) const { return {x + o.x, y + o.y, z + o.z}; }
    V3 operator-(const V3 &o) const { return {x - o.x, y - o.y, z - o.z}; }
    V3 operator*(float k) const { return {x * k, y * k, z * k}; }
    V3 &operator+=(const V3 &o) { x += o.x; y += o.y; z += o.z; return *this; }
    V3 &operator-=(const V3 &o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    V3 unit() const { return *this * (1.0f / length()); }
    static V3 cross(const V3 &a, const V3 &b)
    {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }
    static V3 mix(const V3 &a, const V3 &b, float t) { return a + (b - a) * t; }
};

struct V4 {
    float x = 0, y = 0, z = 0, w = 0;
    V4() = default;
    V4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    V4(const V3 &v, float w) : x(v.x), y(v.y), z(v.z), w(w) {}
};

inline constexpr float PI = 3.14159265358979323846f;

inline float sinf(float a) { return std::sin(a); }
inline float cosf(float a) { return std::cos(a); }
inline float absf(float a) { return std::abs(a); }
inline float maxf(float a, float b) { return std::max(a, b); }
inline float minf(float a, float b) { return std::min(a, b); }
inline float clampf(float x, float a, float b) { return std::max(a, std::min(b, x)); }
inline float clamp01(float x) { return clampf(x, 0, 1); }

inline float smooth(float x)
{
    const float t = clamp01(x);
    return t * t * (3 - 2 * t);
}

inline float frac(float x) { return x - std::floor(x); }

inline float wrapAngle(float a)
{
    float x = std::fmod(a, 2 * PI);
    if (x > PI)
        x -= 2 * PI;
    if (x < -PI)
        x += 2 * PI;
    return x;
}

inline float hypotf(float a, float b) { return std::sqrt(a * a + b * b); }
inline double hypotd(double a, double b) { return std::sqrt(a * a + b * b); }

inline double randomd(double a, double b)
{
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return a + (b - a) * dist(rng);
}

} // namespace cat
