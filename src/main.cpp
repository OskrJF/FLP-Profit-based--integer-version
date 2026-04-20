#include <chrono>
#include <csignal>
#include <cstdlib>
#include <fstream>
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

// --- RESTORED LOCAL INCLUDES ---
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

// --- 1-HOUR TIMEOUT TRACKER & CSV LOGGER ---
FLP_Solution *global_best_solution_ptr = nullptr;
double global_best_cost = 1000000000;                                          // Positive infinity for minimization
std::string global_instance_path = "";                                         // Track instance name for CSV
std::chrono::time_point<std::chrono::high_resolution_clock> global_start_time; // Track time globally for timeout

void track_global_best(const FLP_Solution &sol)
{
  if (global_best_solution_ptr != nullptr)
  {
    // Track the LOWEST cost (that is actually feasible/valid)
    if (sol.get_total_cost() < global_best_cost && sol.get_total_cost() > 0)
    {
      global_best_cost = sol.get_total_cost();
      global_best_solution_ptr->deep_copy(sol);
    }
  }
}

void handle_timeout(int signum)
{
  auto end_time = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> elapsed = end_time - global_start_time;

  // --- CSV TIMEOUT LOGGING ---
  std::ofstream csv_file("results_no_profit.csv", std::ios::app);
  if (csv_file.is_open())
  {
    if (global_best_solution_ptr && global_best_cost < 1000000000)
    {
      // Format: Instance Path, Best Cost, Elapsed Time
      csv_file << global_instance_path << "," << std::fixed << std::setprecision(2) << global_best_cost << "," << std::setprecision(6) << elapsed.count() << "\n";
    }
    else
    {
      // If completely infeasible
      csv_file << global_instance_path << ",INF," << std::setprecision(6) << elapsed.count() << "\n";
    }
    csv_file.close();
  }
  // ---------------------------

  std::cout << "\n===================================================\n";
  std::cout << " [TIMEOUT] 1-Hour limit reached. Halting search.\n";
  if (global_best_solution_ptr && global_best_cost < 1000000000)
  {
    std::cout << " Best Robust Cost found: " << std::fixed << std::setprecision(2) << global_best_cost << "\n";
    global_best_solution_ptr->print(std::cout);
    std::cout << " | Scenarios: [";
    for (int i = 0; i < global_best_solution_ptr->get_number_of_facilities(); ++i)
    {
      if (global_best_solution_ptr->get_scenarios()[i])
        std::cout << i << " ";
    }
    std::cout << "]\n";
  }
  else
  {
    std::cout << " No fully evaluated feasible solution was found in time.\n";
  }
  std::cout << "===================================================\n";
  std::exit(124); // Exit with standard timeout code
}
// ------------------------------

int main(int argc, char *argv[])
{
  if (argc < 3)
  {
    std::cerr << "Usage: " << argv[0] << " <instance_file> <budget>\n";
    return 1;
  }
  std::string file_path = argv[1];
  global_instance_path = file_path; // Set for the CSV logger
  int budget_param = std::stoi(argv[2]);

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

  MIPGUROBIGAP solver(&data);
  FLP_Ads ads(&data);

  auto improve_outer = ils::cmp::improve_min;
  auto improve_adversary = ils::cmp::improve_max;

  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> ls_scenarios_moves;
  ls_scenarios_moves.push_back(
      ils::make_move<FLP_Solution>(EnumerateScenarios(&data, &ads, &solver)));
  ils::LocalSearch<FLP_Solution, FLP_Data> ls_scenarios(
      &data, std::move(ls_scenarios_moves), improve_adversary);

  std::unique_ptr<ils::MoveWrapper<FLP_Solution>> cons_moves{
      ils::make_move<FLP_Solution>(
          FLP_Constructive(&data, &ads, &ls_scenarios, &solver))};

  ils::Constructive<FLP_Solution, FLP_Data> constructive_engine(
      &data, std::move(cons_moves), improve_outer);

  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> ls_facility_moves;
  ls_facility_moves.push_back(ils::make_move<FLP_Solution>(
      ExchangeFacility(&data, &ads, &ls_scenarios, &solver)));
  ls_facility_moves.push_back(ils::make_move<FLP_Solution>(
      SetFacility(&data, &ads, &ls_scenarios, &solver)));

  ils::LocalSearch<FLP_Solution, FLP_Data> ls_facilities(
      &data, std::move(ls_facility_moves), improve_outer);

  std::vector<std::unique_ptr<ils::MoveWrapper<FLP_Solution>>> pert_moves;
  pert_moves.push_back(ils::make_move<FLP_Solution>(
      ExchangeFacility(&data, &ads, &ls_scenarios, &solver)));
  pert_moves.push_back(ils::make_move<FLP_Solution>(
      SetFacility(&data, &ads, &ls_scenarios, &solver)));

  ils::Perturbation<FLP_Solution, FLP_Data> perturbation_engine(
      &data, std::move(pert_moves), 3);

  int max_restarts = 10;
  int ils_iterations = data.get_number_of_facilities() * 4;

  ils::ILS<FLP_Solution, FLP_Data> ils_engine(
      &data, constructive_engine, ls_facilities, perturbation_engine,
      improve_outer, max_restarts, ils_iterations, true);

  FLP_Solution tracker_sol(&data);
  global_best_solution_ptr = &tracker_sol;
  std::signal(SIGTERM, handle_timeout);
  std::signal(SIGINT, handle_timeout);

  std::cout << "\n>>> Entering Main ILS Search Loop <<<" << std::endl;
  global_start_time = std::chrono::high_resolution_clock::now(); // Start global clock

  FLP_Solution best_solution = ils_engine.run();

  auto end_time = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> elapsed = end_time - global_start_time;

  // --- NORMAL COMPLETION CSV LOGGING ---
  std::ofstream csv_file("results_no_profit.csv", std::ios::app);
  if (csv_file.is_open())
  {
    csv_file << global_instance_path << ","
             << std::fixed << std::setprecision(2) << best_solution.get_total_cost() << ","
             << std::setprecision(6) << elapsed.count() << "\n";
    csv_file.close();
  }
  // -------------------------------------

  std::cout << "\n--- Final Robust Cost-Minimizing Solution ---" << std::endl;
  std::cout << "Total Cost: " << std::fixed << std::setprecision(2) << best_solution.get_total_cost() << "\n";
  std::cout << "Execution Time: " << std::fixed << std::setprecision(6) << elapsed.count() << "s" << std::endl;

  return 0;
}