#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cx::gui {

struct Vec2 {
    float x = 0, y = 0;
    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}
    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
    constexpr bool operator==(const Vec2&) const = default;
};

inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float length(Vec2 v) { return std::sqrt(dot(v, v)); }
inline Vec2 normalize(Vec2 v) {
    float l = length(v);
    return l > 1e-8f ? v / l : Vec2(0, 0);
}

struct Rect {
    Vec2 min, max;
    constexpr Rect() = default;
    constexpr Rect(Vec2 mn, Vec2 mx) : min(mn), max(mx) {}
    constexpr Rect(float x0, float y0, float x1, float y1) : min(x0, y0), max(x1, y1) {}
    constexpr float width() const { return max.x - min.x; }
    constexpr float height() const { return max.y - min.y; }
    constexpr Vec2 size() const { return {width(), height()}; }
    constexpr Vec2 center() const { return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f}; }
    constexpr bool contains(Vec2 p) const { return p.x >= min.x && p.y >= min.y && p.x < max.x && p.y < max.y; }
    constexpr Rect expand(float d) const { return {min.x - d, min.y - d, max.x + d, max.y + d}; }
    constexpr Rect shrink(float d) const { return expand(-d); }
    constexpr Rect translated(Vec2 o) const { return {min + o, max + o}; }
    Rect intersect(const Rect& o) const {
        Rect r{std::max(min.x, o.min.x), std::max(min.y, o.min.y), std::min(max.x, o.max.x), std::min(max.y, o.max.y)};
        r.max.x = std::max(r.max.x, r.min.x);
        r.max.y = std::max(r.max.y, r.min.y);
        return r;
    }
    constexpr bool operator==(const Rect&) const = default;
};

struct Color {
    float r = 0, g = 0, b = 0, a = 1;
    constexpr Color() = default;
    constexpr Color(float r_, float g_, float b_, float a_ = 1) : r(r_), g(g_), b(b_), a(a_) {}
    static constexpr Color hex(uint32_t rgb, float a = 1.f) {
        return {((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a};
    }
    constexpr Color withAlpha(float na) const { return {r, g, b, na}; }
    constexpr Color scaledAlpha(float k) const { return {r, g, b, a * k}; }
    uint32_t pack() const {  // RGBA8, r in the lowest byte
        auto q = [](float v) { return (uint32_t)(std::clamp(v, 0.f, 1.f) * 255.f + 0.5f); };
        return q(r) | (q(g) << 8) | (q(b) << 16) | (q(a) << 24);
    }
    constexpr bool operator==(const Color&) const = default;
};

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline Vec2 lerp(Vec2 a, Vec2 b, float t) { return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)}; }
inline Color lerp(Color a, Color b, float t) {
    return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), lerp(a.a, b.a, t)};
}

// Box shadow. blur == 0 gives a hard-edged shadow (use spread for focus rings).
struct Shadow {
    Vec2 offset{0, 0};
    float blur = 0;
    float spread = 0;
    Color color{0, 0, 0, 0};
};

}  // namespace cx::gui
