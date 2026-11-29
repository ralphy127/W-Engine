#pragma once

#include <cmath>
#include <iosfwd>

namespace utils {

struct f2v;

struct i2v {
    int x{};
    int y{};

    constexpr i2v() = default;
    constexpr i2v(int x, int y) : x(x), y(y) {}

    f2v tof2v() const;

    float length() const { return std::sqrt(static_cast<float>(x * x + y * y)); }

    constexpr i2v operator+(const i2v& other) const { return i2v(x + other.x, y + other.y); }
    constexpr i2v operator-(const i2v& other) const { return i2v(x - other.x, y - other.y); }
    constexpr i2v operator*(const i2v& other) const { return i2v(x * other.x, y * other.y); }
    i2v operator/(const i2v& other) const;

    i2v operator*(float scalar) const;
    i2v operator/(float scalar) const;

    constexpr i2v& operator+=(const i2v& other) { x += other.x; y += other.y; return *this; }
    constexpr i2v& operator-=(const i2v& other) { x -= other.x; y -= other.y; return *this; }
    constexpr i2v& operator*=(int scalar) { x *= scalar; y *= scalar; return *this; }
    i2v& operator/=(int scalar);

    bool operator>(const i2v& other) const { return length() > other.length(); }
    bool operator<(const i2v& other) const { return length() < other.length(); }

    constexpr bool operator==(const i2v& other) const { return x == other.x && y == other.y; }
    constexpr bool operator!=(const i2v& other) const { return !(*this == other); }

    friend std::ostream& operator<<(std::ostream& os, const i2v& v);
};

}
