#pragma once

#include <cmath>
#include <limits>
#include <stdexcept>

namespace ev {

constexpr double infinity = std::numeric_limits<double>::infinity();

// Ignore sub-1e-10 differences so floating-point noise doesn't trigger false relaxations.
constexpr double epsilon = 1e-10;

inline bool improves(double candidate, double current) {
    return candidate < current - epsilon;
}

inline double checked(double value) {
    if (!std::isfinite(value)) {
        throw std::overflow_error("Energy arithmetic overflow");
    }
    return value;
}

}  // namespace ev
