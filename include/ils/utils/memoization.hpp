#pragma once

#include <memory>
#include <unordered_map>

#include "../move/move_desc.hpp"
#include "../move/move_info.hpp"
#include "../move/move_key.hpp"
#include "comparisons.hpp"

struct MSD {
  std::unordered_map<size_t, int> table;

  int get_iteration(size_t hash) {
    auto it = table.find(hash);
    if (it != table.end()) {
      return it->second;
    } else {
      return INT_MAX;
    }
  }

  void insert(size_t hash, int iteration) {
    if (fabs(hash) <= ils::cmp::epsilon(hash, 0.0))
      return;
    table.insert({hash, iteration});
  }

  size_t size() const { return table.size(); }
};

template <size_t MAX_CHANGES> struct MMD {
  std::unordered_map<ils::MoveKey, ils::MoveDesc<MAX_CHANGES>> table;

  ils::MoveDesc<MAX_CHANGES> *get_move_desc(ils::MoveKey key) {
    auto it = table.find(key);
    if (it != table.end()) {
      return &(it->second);
    }
    return nullptr;
  }

  void insert(ils::MoveKey key, ils::MoveDesc<MAX_CHANGES> move_desc) {
    table.insert({key, move_desc});
  }

  size_t size() const { return table.size(); }
};