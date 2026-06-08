#include "constructive_flp.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>

using namespace std;

FLP_Constructive::FLP_Constructive(
    FLP_Data *data, FLP_Ads *ads,
    ils::LocalSearch<FLP_Solution, FLP_Data> *ls_scenarios,
    MIPGUROBIGAP *solver)
    : ils::Move<FLP_Constructive, FLP_Solution, 1>("FLP_Constructive"),
      data_(data),
      ads_(ads),
      ls_scenarios_(ls_scenarios),
      solver_(solver)
{
  temporary_solution_ = FLP_Solution(data);
}

FLP_Constructive::MoveInfoType FLP_Constructive::search_impl(
    FLP_Solution &solution, bool (*improve_cmp)(double, double))
{
  MoveInfoType move_info;
  move_info.has_move = true;
  return move_info;
}


void FLP_Constructive::apply_impl(FLP_Solution &solution,
                                  const MoveInfoType &move_info)
{
  // std::cout << "\n[Constructive] Starting initial random setup..." << std::endl;
  int n = data_->get_number_of_facilities();
  int m = data_->get_number_of_clients();
  int budget = data_->get_budget();

  vector<bool> open_facilities(n, false);
  vector<bool> scenarios(n, false);

  vector<int> indices(n);
  iota(indices.begin(), indices.end(), 0);

  sort_facilities_idx(data_->get_facilities(), indices);
  custom_shuffle(indices);

  int alpha = n;
  open_n_facilities(open_facilities, indices, alpha);

  random_scenarios(scenarios, indices, budget);

  for (int i = 0; i < n; ++i)
  {
    if (open_facilities[i])
      solution.set_open_facility(i);
    else
      solution.close_facility(i);

    if (scenarios[i])
      solution.set_scenario(i);
    else
      solution.unset_scenario(i);
  }
  // std::cout << "[Constructive] Facilities opened. Doing first Gurobi solve..." << std::endl;
  solution.update();
  solver_->solve(solution);
  // std::cout << "[Constructive] First solve done. Unleashing the Adversary..." << std::endl;
  (*ls_scenarios_)(solution);
  // std::cout << "[Constructive] Initialization Complete! Total Cost: " << solution.get_total_cost() << "\n\n";
}

double FLP_Constructive::evaluate_impl(FLP_Solution &solution,
                                       const MoveInfoType &move_info)
{
  return 0.0;
}

FLP_Constructive::MoveInfoType FLP_Constructive::random_move_impl(
    FLP_Solution &solution)
{
  return MoveInfoType();
}

// void FLP_Constructive::sort_facilities_idx(const vector<Facility> &facilities,
//                                            vector<int> &indices)
// {
//   sort(indices.begin(), indices.end(), [&facilities](int i, int j)
//        { return (facilities[i].facility_capacity_ /
//                  facilities[i].facility_opening_cost_) >
//                 (facilities[j].facility_capacity_ /
//                  facilities[j].facility_opening_cost_); });
// }

void FLP_Constructive::sort_facilities_idx(const vector<Facility> &facilities,
                                           vector<int> &indices)
{
  sort(indices.begin(), indices.end(), [&facilities](int i, int j)
       { 
         // Cross-multiplication to avoid division-by-zero vulnerabilities
         return (facilities[i].facility_capacity_ * facilities[j].facility_opening_cost_) >
                (facilities[j].facility_capacity_ * facilities[i].facility_opening_cost_); 
       });
}

int FLP_Constructive::biased_random_selection(vector<int> &vec)
{
  int n = vec.size();
  vector<int> weights(n);
  int weightSum = 0;

  for (int i = 0; i < n; ++i)
  {
    weights[i] = n - i;
    weightSum += weights[i];
  }

  int randomValue = rand() % weightSum;
  int cumulativeWeight = 0;

  for (int i = 0; i < n; ++i)
  {
    cumulativeWeight += weights[i];
    if (randomValue < cumulativeWeight)
    {
      int selected = vec[i];

      vec[i] = vec.back();
      vec.pop_back();

      return selected;
    }
  }

  // Fallback if loop finishes (grabs the last element)
  int selected = vec.back();
  vec.pop_back();
  return selected;
}

void FLP_Constructive::custom_shuffle(vector<int> &vec)
{
  vector<int> shuffledVec;
  while (!vec.empty())
  {
    int selected = biased_random_selection(vec);
    shuffledVec.push_back(selected);
  }
  vec = shuffledVec;
}

void FLP_Constructive::open_n_facilities(vector<bool> &open_facilities,
                                         vector<int> &indices, int alpha)
{
  for (int i = 0; i < alpha; ++i)
  {
    open_facilities[indices[i]] = true;
  }
}

void FLP_Constructive::my_shuffle(vector<int> &vec, size_t k)
{
  for (int i = k - 1; i > 0; --i)
  {
    size_t j = rand() % (i + 1);
    swap(vec[i], vec[j]);
  }
}

void FLP_Constructive::random_scenarios(vector<bool> &scenarios,
                                        vector<int> &indices, int budget)
{
  my_shuffle(indices, data_->get_number_of_facilities() / 2);
  for (int b = 0; b < budget; b++)
  {
    scenarios[indices[b]] = true;
  }
}