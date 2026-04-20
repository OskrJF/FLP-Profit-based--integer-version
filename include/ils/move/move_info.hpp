#pragma once

#include <array>
#include <cstddef>

namespace ils {

template <size_t MAX_CHANGES> struct MoveInfo {
  std::array<int, MAX_CHANGES> pos;
  std::array<int, MAX_CHANGES> val;
  bool has_move = false;
  bool is_enumeration = false;
  double delta = 0.0;

  MoveInfo() {
    is_enumeration = false;
    pos.fill(-1);
    val.fill(-1);
  }

  MoveInfo(bool is_enumeration_) : is_enumeration(is_enumeration_) {
    pos.fill(-1);
    val.fill(-1);
  }

  bool operator==(const MoveInfo &move) const {
    if (is_enumeration != move.is_enumeration)
      return false;

    for (size_t i = 0; i < MAX_CHANGES; ++i) {
      if (pos[i] != move.pos[i] || val[i] != move.val[i])
        return false;
    }
    return true;
  }
};

} // namespace ils