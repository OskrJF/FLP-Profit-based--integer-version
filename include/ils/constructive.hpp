#pragma once

#include <iostream>
#include <memory>
#include <vector>

#include "move/move_wrapper.hpp"
#include "utils/randomness.hpp"
namespace ils {
template <typename SolutionType, typename DataType> class Constructive {
  DataType *data;
  std::unique_ptr<MoveWrapper<SolutionType>> heuristic;
  bool (*improve_cmp)(double, double);

public:
  Constructive(DataType *data,
               std::unique_ptr<MoveWrapper<SolutionType>> heuristic,
               bool (*improve_cmp)(double, double))
      : data(data), heuristic(std::move(heuristic)), improve_cmp(improve_cmp) {

    if (!this->heuristic) {
      std::cout << "Error: Constructive has no heuristic!\n";
      exit(1);
    }
  }

  SolutionType operator()() {
    SolutionType solution(data);
    if (!this->heuristic->apply_best(solution, improve_cmp)) {
      std::cout << "Warning: Constructive heuristic could not improve initial "
                   "solution!\n";
    }
    return solution;
  }
};

} // namespace ils
