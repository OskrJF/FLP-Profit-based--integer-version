#pragma once

#include <memory>
#include <utility>

namespace ils {

// ======================================================
// Type-erased interface (what LocalSearch sees)
// ======================================================
template <typename SolutionType> class MoveWrapper {
public:
  virtual ~MoveWrapper() = default;

  // Search best move and apply it if improving
  virtual bool apply_best(SolutionType &solution,
                          bool (*improve_cmp)(double, double)) = 0;

  // Apply a random move
  virtual void apply_random(SolutionType &solution) = 0;

  // Was the last search an enumeration?
  virtual bool last_was_enumeration() const = 0;
};

// ======================================================
// Concrete wrapper (binds a MoveType with its MoveInfo)
// ======================================================
template <typename MoveType, typename SolutionType>
class MoveWrapperImpl final : public MoveWrapper<SolutionType> {
public:
  using MoveInfoType = typename MoveType::MoveInfoType;

  explicit MoveWrapperImpl(MoveType &&m) : move(std::forward<MoveType>(m)) {}

  bool apply_best(SolutionType &solution,
                  bool (*improve_cmp)(double, double)) override {
    last_move = move.search(solution, improve_cmp);

    if (!last_move.has_move)
      return false;

    move.apply(solution, last_move);
    return true;
  }

  void apply_random(SolutionType &solution) override {
    last_move = move.random_move(solution);
    if (last_move.has_move)
      move.apply(solution, last_move);
  }

  bool last_was_enumeration() const override {
    return last_move.is_enumeration;
  }

private:
  MoveType move;
  MoveInfoType last_move{};
};

// ======================================================
// Factory function (user-facing)
// ======================================================
template <typename SolutionType, typename MoveType>
std::unique_ptr<MoveWrapper<SolutionType>> make_move(MoveType &&m) {
  return std::make_unique<
      MoveWrapperImpl<std::decay_t<MoveType>, SolutionType>>(
      std::forward<MoveType>(m));
}

} // namespace ils
