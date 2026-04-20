#pragma once

#include <cstddef>

#include "move_info.hpp"

namespace ils {

enum MOVEDESCSTATUS { UNVISITED = -1, UNCHANGEABLE = 0, CHANGEABLE = 1 };

template <size_t MAX_CHANGES> struct MoveDesc {
  //-1 not visited, 0 visited but not valid, 1 visited and valid
  MOVEDESCSTATUS status;
  MoveInfo<MAX_CHANGES> moveInfo;
  MoveDesc() : status(UNVISITED), moveInfo(MoveInfo<MAX_CHANGES>()) {}
  MoveDesc(MOVEDESCSTATUS status, MoveInfo<MAX_CHANGES> moveInfo)
      : status(status), moveInfo(moveInfo) {}
};

} // namespace ils