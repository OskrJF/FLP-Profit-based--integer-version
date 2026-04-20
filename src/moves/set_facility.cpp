#include "moves/set_facility.hpp"
#include <iostream>
#include <algorithm>

SetFacility::SetFacility(
    FLP_Data *data, FLP_Ads *ads,
    ils::LocalSearch<FLP_Solution, FLP_Data> *local_search_scenarios,
    MIPGUROBIGAP *solver)
    : ils::Move<SetFacility, FLP_Solution, 1>("SetFacility"),
      data_(data),
      ads_(ads),
      solver_(solver),
      local_search_scenarios_(local_search_scenarios),
      temporary_solution_(data) {}

SetFacility::MoveInfoType SetFacility::search_impl(FLP_Solution &solution,
                                                   bool (*improve_cmp)(double, double))
{
  int number_of_facilities = data_->get_number_of_facilities();

  bool needs_cure = true;
  const auto &sc = solution.get_scenarios();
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
    (*local_search_scenarios_)(solution);
  }

  size_t sol_hash = solution.get_hash();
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

  double eval;
  double best_eval = solution.get_total_cost();
  MoveInfoType best_move_info;
  best_move_info.has_move = false;

  // --- SMART ULB ORDERING ---
  struct Candidate
  {
    MoveInfoType info;
    double ulb;
  };
  std::vector<Candidate> candidates;

  temporary_solution_.deep_copy(solution);

  for (int i = 0; i < number_of_facilities; ++i)
  {
    MoveInfoType move_info;
    move_info.pos[0] = i;
    move_info.val[0] = solution.get_open_facilities()[i];

    bool currently_open = move_info.val[0];

    // Apply move safely to temporary_solution
    if (currently_open)
    {
      if (temporary_solution_.get_facility_count() > budget)
      {
        temporary_solution_.close_facility(i);
      }
      else
      {
        continue; // Skip invalid move: must maintain at least 'budget' open facilities
      }
    }
    else
    {
      temporary_solution_.set_open_facility(i);
    }

    temporary_solution_.update();
    double ulb = solver_->uncapacitated_lower_bound(temporary_solution_);

    // --- INVERTED PRUNING (Cost Minimization) ---
    // If the theoretical minimum cost (ULB) is already worse (higher) than our
    // current best, capacity constraints will only make it worse. Discard it.
    if (ulb < best_eval)
    {
      candidates.push_back({move_info, ulb});
    }

    // Undo move to restore temporary_solution
    if (currently_open)
      temporary_solution_.set_open_facility(i);
    else
      temporary_solution_.close_facility(i);
  }

  // --- INVERTED SORTING (Ascending) ---
  // Test layouts with the lowest theoretical cost first
  std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b)
            { return a.ulb < b.ulb; });

  // --- EXACT EVALUATION PHASE ---
  for (const auto &cand : candidates)
  {
    eval = evaluate_impl(solution, cand.info, best_eval);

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
      // We found a better layout. Since the list is sorted by theoretical best,
      // we take this win immediately and skip the rest of the Gurobi solves!
      scenario_cache_[sol_hash] = worst_scenario_ids_;
      ils::MoveDesc<1> new_desc(ils::CHANGEABLE, best_move_info);
      this->mmd.insert(key, new_desc);
      return best_move_info;
    }
  }

  if (best_move_info.has_move)
  {
    scenario_cache_[sol_hash] = worst_scenario_ids_;
  }

  ils::MOVEDESCSTATUS status = best_move_info.has_move ? ils::CHANGEABLE : ils::UNCHANGEABLE;
  ils::MoveDesc<1> new_desc(status, best_move_info);
  this->mmd.insert(key, new_desc);
  return best_move_info;
}

int SetFacility::evaluate_impl(FLP_Solution &solution,
                               const MoveInfoType &move_info, int best_eval_so_far)
{
  int pos_1 = move_info.pos[0];
  bool currently_open = move_info.val[0];

  temporary_solution_.deep_copy(solution);

  // Apply the move (Toggle the facility)
  if (currently_open)
    temporary_solution_.close_facility(pos_1);
  else
    temporary_solution_.set_open_facility(pos_1);

  // --- PROPOSITION 7 check ---
  if (temporary_solution_.get_open_cost() >= best_eval_so_far)
  {
    return 1000000000; // Updated to integer penalty
  }

  temporary_solution_.update();
  solver_->solve(temporary_solution_);

  // --- PROPOSITION 8 check (FIXED) ---
  // Pure integer comparison.
  if (temporary_solution_.get_total_cost() >= best_eval_so_far)
  {
    return temporary_solution_.get_total_cost();
  }

  (*local_search_scenarios_)(temporary_solution_);

  return temporary_solution_.get_total_cost();
}

SetFacility::MoveInfoType SetFacility::random_move_impl(FLP_Solution &solution)
{
  int number_of_facilities = data_->get_number_of_facilities();
  int n_open_facilities = solution.get_facility_count();
  int n_close_facilities = number_of_facilities - n_open_facilities;

  int pos;
  int budget = data_->get_budget();

  if (n_open_facilities > budget)
  {
    pos = rand() % number_of_facilities;
  }
  else
  {
    pos = solution.get_inactive_facility_id(rand() % n_close_facilities);
  }

  MoveInfoType move_info;
  move_info.pos[0] = pos;
  move_info.val[0] = solution.get_open_facilities()[pos];
  move_info.has_move = true;
  move_info.delta = 1000000000;
  return move_info;
}

extern void track_global_best(const FLP_Solution &sol);

void SetFacility::apply_impl(FLP_Solution &solution, const MoveInfoType &move_info)
{
  int pos_1 = move_info.pos[0];
  int val_1 = move_info.val[0];
  int number_of_facilities = data_->get_number_of_facilities();

  if (val_1)
    solution.close_facility(pos_1);
  else
    solution.set_open_facility(pos_1);

  for (int i = 0; i < number_of_facilities; i++)
    solution.unset_scenario(i);

  if (move_info.delta == 1000000000)
  {
    solution.update();
    solver_->solve(solution);
  }
  else if (worst_scenario_ids_.empty() || worst_scenario_ids_[0] == -1)
  {
    solution.update();
    solver_->solve(solution);
    (*local_search_scenarios_)(solution);
  }
  else
  {
    for (size_t i = 0; i < worst_scenario_ids_.size() && worst_scenario_ids_[i] != -1; i++)
    {
      solution.set_scenario(worst_scenario_ids_[i]);
    }
    solution.update();
    solver_->solve(solution);
  }
  track_global_best(solution);
}