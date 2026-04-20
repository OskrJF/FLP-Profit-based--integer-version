#pragma once

#include "constructive.hpp"
#include "local_search.hpp"
#include "perturbation.hpp"
#include "utils/memoization.hpp"
#include "utils/traits.hpp"

namespace ils {
template <typename SolutionType, typename DataType> class ILS {
  int I_r, I_ils;
  DataType *data;
  SolutionType best_solution;
  Constructive<SolutionType, DataType> &constructive;
  LocalSearch<SolutionType, DataType> &local_search;
  Perturbation<SolutionType, DataType> &perturbation;
  bool (*improve_cmp)(double, double);
  bool activate_msd;
  MSD msd;

public:
  ILS(DataType *data, Constructive<SolutionType, DataType> &constructive,
      LocalSearch<SolutionType, DataType> &local_search,
      Perturbation<SolutionType, DataType> &perturbation,
      bool (*improve_cmp)(double, double), int I_r, int I_ils,
      bool activate_msd = true)
      : data(data), constructive(constructive), local_search(local_search),
        perturbation(perturbation), improve_cmp(improve_cmp),
        best_solution(data), I_r(I_r), I_ils(I_ils),
        activate_msd(activate_msd) {}

  static_assert(ils::detail::has_get_total_cost_v<SolutionType>,
                "\n\nSolutionType must implement: double get_total_cost()\n");

  static_assert(ils::detail::has_get_hash_v<SolutionType>,
                "\n\nSolutionType must implement: double get_hash()\n");

  SolutionType run() {
    SolutionType curr_solution(data);
    int i_ils, local_optima_iter;

    for (int i_r = 0; i_r < I_r; ++i_r) {
      // Construction Phase
      SolutionType best_iter_solution = constructive();
      curr_solution = best_iter_solution;
      i_ils = 1;

      while (i_ils <= I_ils) {
        // Local Search Phase
        local_search(curr_solution);

        // MSD check
        if (activate_msd) {
          local_optima_iter = msd.get_iteration(curr_solution.get_hash());
          if (local_optima_iter < i_r) {
            // puts("Solution already visited, skipping...");
            break;
          } else if (local_optima_iter > I_r) {
            msd.insert(curr_solution.get_hash(), i_r);
          }
        }

        // Acceptance criterion
        if (improve_cmp(curr_solution.get_total_cost(),
                        best_iter_solution.get_total_cost())) {

          best_iter_solution = curr_solution;
          i_ils = 0;
        }
        // Perturbation Phase
        curr_solution = best_iter_solution;
        perturbation(curr_solution);
        ++i_ils;
      }

      if (improve_cmp(best_iter_solution.get_total_cost(),
                      best_solution.get_total_cost())) {
        best_solution = std::move(best_iter_solution);
      }
    }
    return best_solution;
  }
};
} // namespace ils