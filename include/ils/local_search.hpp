#pragma once
#include "move/move_wrapper.hpp"
#include "utils/randomness.hpp"
#include <iostream>
#include <memory>
#include <vector>

namespace ils {

template <typename SolutionType, typename DataType> class LocalSearch {
  DataType *data;
  std::vector<int> ids;
  std::vector<std::unique_ptr<MoveWrapper<SolutionType>>> moves;
  bool (*improve_cmp)(double, double);

public:
  LocalSearch(DataType *data,
              std::vector<std::unique_ptr<MoveWrapper<SolutionType>>> moves,
              bool (*improve_cmp)(double, double))
      : data(data), moves(std::move(moves)), improve_cmp(improve_cmp) {

    if (this->moves.empty()) {
      std::cout << "Error: LocalSearch has no moves!\n";
      exit(1);
    }

    ids.reserve(this->moves.size());
    for (size_t i = 0; i < this->moves.size(); ++i) {
      ids.push_back(i);
    }
  }

  bool operator()(SolutionType &solution) {
    bool improved = false;
    int id;
    ils::random::my_shuffle(ids);
    for (size_t i = 0; i < ids.size(); ++i) {
      id = ids[i];
      if (this->moves[id]->apply_best(solution, improve_cmp)) {
        ils::random::my_shuffle(ids);
        i = static_cast<size_t>(-1);
        improved = true;
      }
      if (this->moves[id]->last_was_enumeration()) {
        break;
      }
    }
    return improved;
  }
};

} // namespace ils
