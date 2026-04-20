#pragma once

#include <cstdlib>
#include <memory>
#include <vector>

#include "move/move_wrapper.hpp"
#include "utils/randomness.hpp"

namespace ils {

template <typename SolutionType, typename DataType> class Perturbation {
  DataType *data;
  std::vector<std::unique_ptr<MoveWrapper<SolutionType>>> moves;
  int num_pert;

public:
  Perturbation(DataType *data,
               std::vector<std::unique_ptr<MoveWrapper<SolutionType>>> moves,
               int num_pert)
      : data(data), moves(std::move(moves)), num_pert(num_pert) {}

  void operator()(SolutionType &solution) {
    int id;

    if (!moves.empty()) {
      for (int i = 0; i < num_pert; ++i) {
        id = rand() % moves.size();
        moves[id]->apply_random(solution);
      }
    }
  }
};

} // namespace ils
