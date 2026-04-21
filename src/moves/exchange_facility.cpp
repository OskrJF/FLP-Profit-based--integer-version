#include "moves/exchange_facility.hpp"
#include <iostream>
#include <algorithm>

ExchangeFacility::ExchangeFacility(
    FLP_Data *data, FLP_Ads *ads, ils::LocalSearch<FLP_Solution, FLP_Data> *local_search_scenarios_,
    MIPGUROBIGAP *solver)
    : ils::Move<ExchangeFacility, FLP_Solution, 2>("ExchangeFacility"),
      data_(data),
      ads_(ads),
      solver_(solver),
      local_search_scenarios_(local_search_scenarios_),
      temporary_solution_(data) {}

ExchangeFacility::MoveInfoType ExchangeFacility::search_impl(
    FLP_Solution &sol, bool (*improve_cmp)(double, double))
{
  int number_of_facilities = data_->get_number_of_facilities();

  bool needs_cure = true;
  const auto &sc = sol.get_scenarios();
  for (int i = 0; i < number_of_facilities; i++)
  {
    if (sc[i])
    {
      needs_cure = false;
      break;
    }
  }
  if (needs_cure)
  {
    (*local_search_scenarios_)(sol);
  }

  size_t sol_hash = sol.get_hash();
  ils::MoveKey key(sol_hash, -1);
  int budget = data_->get_budget();
  worst_scenario_ids_.resize(budget);

  if (auto move_desc = this->mmd.get_move_desc(key))
  {
    if (scenario_cache_.find(sol_hash) != scenario_cache_.end())
    {
      worst_scenario_ids_ = scenario_cache_[sol_hash];
    }
    else
    {
      std::fill(worst_scenario_ids_.begin(), worst_scenario_ids_.end(), -1);
    }
    return move_desc->moveInfo;
  }

  int eval;
  int best_eval = sol.get_total_cost();
  MoveInfoType best_move_info;
  best_move_info.has_move = false;

  // --- SMART ULB ORDERING FOR EXCHANGE ---
  struct Candidate
  {
    MoveInfoType info;
    int uub;
  };
  std::vector<Candidate> candidates;

  temporary_solution_.deep_copy(sol);
  int n_open = sol.get_facility_count();
  int n_closed = number_of_facilities - n_open;

  // Only iterate over valid combinations (Swap 1 Open with 1 Closed)
  for (int idx_open = 0; idx_open < n_open; ++idx_open)
  {
    int i = sol.get_active_facility_id(idx_open);
    for (int idx_closed = 0; idx_closed < n_closed; ++idx_closed)
    {
      int j = sol.get_inactive_facility_id(idx_closed);

      MoveInfoType move_info;
      move_info.pos[0] = i;
      move_info.pos[1] = j;

      // Apply move in-place
      temporary_solution_.close_facility(i);
      temporary_solution_.set_open_facility(j);
      temporary_solution_.update();

      int uub = solver_->uncapacitated_upper_bound(temporary_solution_);

      // --- INVERTED PRUNING (Cost Minimization) ---
      if (uub > best_eval)
      {
        candidates.push_back({move_info, uub});
      }

      // Undo move in-place
      temporary_solution_.set_open_facility(i);
      temporary_solution_.close_facility(j);
    }
  }

  // --- INVERTED SORTING (Ascending) ---
  std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b)
            { return a.uub > b.uub; });

  // --- EXACT EVALUATION PHASE ---
  for (const auto &cand : candidates)
  {
    eval = evaluate_impl(sol, cand.info, best_eval);

    if (improve_cmp(eval, best_eval))
    {
      best_eval = eval;
      best_move_info = cand.info;
      best_move_info.has_move = true;
      best_move_info.delta = eval;

      std::fill(worst_scenario_ids_.begin(), worst_scenario_ids_.end(), -1);
      int idx = 0;
      const auto &current_scenarios = temporary_solution_.get_scenarios();
      for (int k = 0; k < number_of_facilities; ++k)
      {
        if (current_scenarios[k])
          worst_scenario_ids_[idx++] = k;
      }
      scenario_cache_[sol_hash] = worst_scenario_ids_;
      ils::MoveDesc<2> new_desc(ils::CHANGEABLE, best_move_info);
      this->mmd.insert(key, new_desc);
      return best_move_info;
    }
  }

  if (best_move_info.has_move)
  {
    scenario_cache_[sol_hash] = worst_scenario_ids_;
  }

  ils::MOVEDESCSTATUS status = best_move_info.has_move ? ils::CHANGEABLE : ils::UNCHANGEABLE;
  ils::MoveDesc<2> new_desc(status, best_move_info);
  this->mmd.insert(key, new_desc);
  return best_move_info;
}

int ExchangeFacility::evaluate_impl(FLP_Solution &solution,
                                    const MoveInfoType &move_info, int best_eval_so_far)
{
  int pos_1 = move_info.pos[0];
  int pos_2 = move_info.pos[1];

  temporary_solution_.deep_copy(solution);

  // Apply the swap...
  bool is_open_1 = temporary_solution_.get_open_facility(pos_1);
  bool is_open_2 = temporary_solution_.get_open_facility(pos_2);
  if (is_open_1)
    temporary_solution_.set_open_facility(pos_2);
  else
    temporary_solution_.close_facility(pos_2);

  if (is_open_2)
    temporary_solution_.set_open_facility(pos_1);
  else
    temporary_solution_.close_facility(pos_1);

  temporary_solution_.update();

  // --- PROPOSITION 7 (Profit Equivalent): UUB Pruning ---
  // The maximum possible profit is bounded by the UUB.
  int uub = solver_->uncapacitated_upper_bound(temporary_solution_);
  if (uub <= best_eval_so_far)
  {
    return -INF_PENALTY; // Return massive negative profit
  }
 // Here we moved the swap logic above* the UUB calculation bc
 // the UUB needs to evaluate the layout after* the sxap has occurred. 

  solver_->solve(temporary_solution_);

  // --- PROPOSITION 8: Lower Bound Pruning (FIXED) ---
  if (temporary_solution_.get_total_cost() <= best_eval_so_far)
  {
    return temporary_solution_.get_total_cost();
  }

  (*local_search_scenarios_)(temporary_solution_);

  return temporary_solution_.get_total_cost();
}

ExchangeFacility::MoveInfoType ExchangeFacility::random_move_impl(FLP_Solution &solution)
{
  int number_of_facilities = data_->get_number_of_facilities();
  MoveInfoType move;
  move.has_move = false;
  int n_open = solution.get_facility_count();
  if (n_open == 0 || n_open == number_of_facilities)
    return move;

  move.pos[0] = solution.get_active_facility_id(rand() % n_open);
  move.pos[1] = solution.get_inactive_facility_id(rand() % (number_of_facilities - n_open));
  move.has_move = true;
  move.delta = -INF_PENALTY;
  return move;
}

void ExchangeFacility::apply_impl(FLP_Solution &sol, const MoveInfoType &move_info)
{
  int pos_1 = move_info.pos[0];
  int pos_2 = move_info.pos[1];
  bool is_open_1 = sol.get_open_facilities()[pos_1];
  bool is_open_2 = sol.get_open_facilities()[pos_2];
  if (is_open_1)
    sol.set_open_facility(pos_2);
  else
    sol.close_facility(pos_2);
  if (is_open_2)
    sol.set_open_facility(pos_1);
  else
    sol.close_facility(pos_1);

  int n = data_->get_number_of_facilities();
  for (int i = 0; i < n; i++)
    sol.unset_scenario(i);

  if (move_info.delta == -INF_PENALTY)
  {
    sol.update();
    solver_->solve(sol);
  }
  else if (worst_scenario_ids_.empty() || worst_scenario_ids_[0] == -1)
  {
    sol.update();
    solver_->solve(sol);
    (*local_search_scenarios_)(sol);
  }
  else
  {
    for (size_t i = 0; i < worst_scenario_ids_.size() && worst_scenario_ids_[i] != -1; i++)
    {
      sol.set_scenario(worst_scenario_ids_[i]);
    }
    sol.update();
    solver_->solve(sol);
  }
}
