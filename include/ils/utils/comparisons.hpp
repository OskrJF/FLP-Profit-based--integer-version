#pragma once

#include <cmath>
#include <limits>
#include <string>

namespace ils::cmp {

constexpr inline double epsilon(double a, double b) {
  return std::max(fabs(a + b) * 1e-7, 1e-10);
}

constexpr inline bool improve_min(double current, double best) {
  return (current - best) < -epsilon(current, best);
}

constexpr inline bool improve_max(double current, double best) {
  return (current - best) > epsilon(current, best);
}

constexpr inline bool is_equal(double current, double best) {
  return fabs(current - best) < epsilon(current, best);
}
} // namespace ils::cmp