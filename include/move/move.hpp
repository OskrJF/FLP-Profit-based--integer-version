#pragma once

#include <chrono>
#include <string>

#include "ils/utils/memoization.hpp" 
#include "move_info.hpp"

namespace ils {

/**
 * CRTP Base class for all moves.
 * @tparam Derived The specific move class (e.g., ExchangeFacility).
 * @tparam SolutionType The solution class (e.g., FLP_Solution).
 * @tparam MAX_CHANGES Size of the move info arrays (e.g., 2 for a swap).
 */
template <typename Derived, typename SolutionType, size_t MAX_CHANGES>
class Move {
public:
  using MoveInfoType = MoveInfo<MAX_CHANGES>;

  std::string name_;
  
  MMD<MAX_CHANGES> mmd_;

  std::chrono::nanoseconds total_eval_time_{0};
  std::chrono::nanoseconds total_search_time_{0};
  std::chrono::nanoseconds total_apply_time_{0};

  explicit Move(std::string name) : name_(std::move(name)) {}
  virtual ~Move() = default;

  MoveInfoType search(SolutionType &solution,
                      bool (*improve_cmp)(double, double)) {
    return static_cast<Derived *>(this)->search_impl(solution, improve_cmp);
  }

  MoveInfoType random_move(SolutionType &solution) {
    return static_cast<Derived *>(this)->random_move_impl(solution);
  }

  void apply(SolutionType &solution, const MoveInfoType &move_info) {
    static_cast<Derived *>(this)->apply_impl(solution, move_info);
  }

  double evaluate(SolutionType &solution, const MoveInfoType &move_info) {
    return static_cast<Derived *>(this)->evaluate_impl(solution, move_info);
  }
};

} // namespace ils