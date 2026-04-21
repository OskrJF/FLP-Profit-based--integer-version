#pragma once

#include "gurobi_c++.h"
#include "flp_data.hpp"
#include "flp_solution.hpp"
#include <chrono>
#include <memory>
#include <vector>
#include <numeric>

class MIPGUROBIGAP
{
public:
    std::chrono::nanoseconds totalTime;
    int calls_;
    int n_times_1_, n_times_2_;

private:
    int num_facilities_, num_customers_;
    FLP_Data *data_;
    const std::vector<Customer> &customers_;
    const std::vector<Facility> &facilities_;
    const std::vector<int> &travel_time_;
    std::vector<uint8_t> valid_arcs_1D_;
    std::vector<std::vector<int>> valid_customers_per_fac_;
    std::vector<std::vector<int>> valid_facilities_per_cust_;

    std::unique_ptr<GRBEnv> env_;
    std::unique_ptr<GRBModel> model_;

    std::vector<std::vector<GRBVar>> assignment_vars_;
    std::vector<GRBConstr> capacity_constraints_;
    std::vector<std::vector<GRBConstr>> y_domain_constraints_;

    std::vector<int> start_val_;
    std::vector<std::vector<int>> sorted_tasks_agents_;
    std::vector<std::pair<int, int>> alternatives_1_;
    std::vector<std::pair<int, int>> alternatives_2_;
    std::vector<int> loads_1_, loads_2_;
    std::vector<uint8_t> is_task_assigned_1_, is_task_assigned_2_;
    std::vector<std::vector<uint8_t>> start_y_;
    int start_obj_;

    void build();
    void update(const std::vector<uint8_t> &open_facilities, const std::vector<uint8_t> &scenarios);
    void extractSolution(FLP_Solution &solution);
    int solveModel(FLP_Solution &solution, bool use_cache = false);

    void start_heuristic(const std::vector<uint8_t> &open_facilities, const std::vector<uint8_t> &scenarios);
    void write_file(const std::vector<uint8_t> &open_facilities, const std::vector<uint8_t> &scenarios);

public:
    explicit MIPGUROBIGAP(FLP_Data *data);
    ~MIPGUROBIGAP();
    std::unordered_map<uint64_t, int> solve_cache_;
    int cache_hits_ = 0;
    MIPGUROBIGAP(const MIPGUROBIGAP &) = delete;
    MIPGUROBIGAP &operator=(const MIPGUROBIGAP &) = delete;
    int uncapacitated_upper_bound(FLP_Solution &solution);
    void solve(FLP_Solution &solution);
    int evaluate(FLP_Solution &solution);
    int pre_evaluate(FLP_Solution &solution);
};
