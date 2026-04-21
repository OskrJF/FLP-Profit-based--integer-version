#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <ils/constructive.hpp>
#include <ils/ils.hpp>
#include <ils/local_search.hpp>
#include <ils/perturbation.hpp>
#include <ils/utils/comparisons.hpp>

#include "flp_data.hpp"
#include "flp_solution.hpp"
#include "flp_ads.hpp"
#include "evaluations/gurobi_mip_gap.hpp"
#include "constructive_flp.hpp"
#include "moves/enumerate_scenarios.hpp"
#include "moves/exchange_facility.hpp"
#include "moves/set_facility.hpp"
#include "moves/relocate_scenarios.hpp"

using namespace ils;
using namespace std;

int main(int argc, char *argv[])
{
  if (argc < 3)
  {
    std::cerr << "Usage: " << argv[0] << " <instance_file> <budget>\n";
    return 1;
  }

  std::string file_path = argv[1];
  int budget_param = std::stoi(argv[2]);

  // 1. Load Data
  FLP_Data data;
  try
  {
    data.instantiate_data(file_path, false);
    data.set_budget(budget_param);
  }
  catch (const std::exception &e)
  {
    std::cerr << "Error loading data: " << e.what() << "\n";
    return 1;
  }
  std::cout << "Instance: " << file_path << " | Budget: " << budget_param << "\n";

  // 2. Initialize Solver and ADS
  MIPGUROBIGAP solver(&data);
  FLP_Ads ads(&data);

  auto improve_outer = ils::cmp::improve_max; // Planner maximizes profit
  auto improve_adversary = ils::cmp::improve_min; // Adversary minimizes profit

  // 3. Configure Adversary (Scenarios)
  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> ls_scenarios_moves;
  ls_scenarios_moves.push_back(
      ils::make_move<FLP_Solution>(EnumerateScenarios(&data, &ads, &solver)));
  ils::LocalSearch<FLP_Solution, FLP_Data> ls_scenarios(
      &data, std::move(ls_scenarios_moves), improve_adversary);

  // 4. Configure Constructive Heuristic
  std::unique_ptr<ils::MoveWrapper<FLP_Solution>> cons_moves{
      ils::make_move<FLP_Solution>(
          FLP_Constructive(&data, &ads, &ls_scenarios, &solver))};
  ils::Constructive<FLP_Solution, FLP_Data> constructive_engine(
      &data, std::move(cons_moves), improve_outer);

  // 5. Configure Planner Local Search (Facilities)
  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> ls_facility_moves;
  ls_facility_moves.push_back(ils::make_move<FLP_Solution>(
      ExchangeFacility(&data, &ads, &ls_scenarios, &solver)));
  ls_facility_moves.push_back(ils::make_move<FLP_Solution>(
      SetFacility(&data, &ads, &ls_scenarios, &solver)));
  ils::LocalSearch<FLP_Solution, FLP_Data> ls_facilities(
      &data, std::move(ls_facility_moves), improve_outer);

  // 6. Configure Perturbation
  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> pert_moves;
  pert_moves.push_back(ils::make_move<FLP_Solution>(
      ExchangeFacility(&data, &ads, &ls_scenarios, &solver)));
  pert_moves.push_back(ils::make_move<FLP_Solution>(
      SetFacility(&data, &ads, &ls_scenarios, &solver)));
  ils::Perturbation<FLP_Solution, FLP_Data> perturbation_engine(
      &data, std::move(pert_moves), 3);

  // 7. Initialize and Run ILS
  int max_restarts = 10;
  int ils_iterations = data.get_number_of_facilities() * 4;

  ils::ILS<FLP_Solution, FLP_Data> ils_engine(
      &data, constructive_engine, ls_facilities, perturbation_engine,
      improve_outer, max_restarts, ils_iterations, true);

  std::cout << "\n>>> Entering Main ILS Search Loop <<<" << std::endl;
  auto start_time = std::chrono::high_resolution_clock::now();

  FLP_Solution best_solution = ils_engine.run();

  auto end_time = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> elapsed = end_time - start_time;

  // 8. Final Output
  std::cout << "\n--- Final Robust Profit-Maximizing Solution ---" << std::endl;
  std::cout << "Total Profit: " << std::fixed << std::setprecision(2) << best_solution.get_total_cost() << "\n";
  std::cout << "Execution Time: " << std::fixed << std::setprecision(6) << elapsed.count() << "s" << std::endl;

  return 0;
}