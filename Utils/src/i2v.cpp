#include "Utils/i2v.h"

#include <ostream>
#include <stdexcept>
#include "Utils/f2v.h"

namespace utils {

f2v i2v::tof2v() const {
    return f2v(static_cast<float>(x), static_cast<float>(y));
}

i2v i2v::operator/(const i2v& other) const {
    if (other.x == 0 || other.y == 0) {
        throw std::runtime_error("Division by zero");
    }
    return i2v(x / other.x, y / other.y);
}

i2v i2v::operator*(float scalar) const {
    return i2v(static_cast<int>(x * scalar), static_cast<int>(y * scalar));
}

i2v i2v::operator/(float scalar) const {
    if (scalar == 0.f) {
        throw std::runtime_error("Division by zero");
    }
    return i2v(static_cast<int>(x / scalar), static_cast<int>(y / scalar));
}

i2v& i2v::operator/=(int scalar) {
    if (scalar == 0) {
        throw std::runtime_error("Division by zero");
    }
    x /= scalar;
    y /= scalar;
    return *this;
}

std::ostream& operator<<(std::ostream& os, const i2v& v) {
    return os << "[" << v.x << ", " << v.y << "]";
}

}