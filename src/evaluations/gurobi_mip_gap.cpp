#include "evaluations/gurobi_mip_gap.hpp"
#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <fstream>

using namespace std;

MIPGUROBIGAP::MIPGUROBIGAP(FLP_Data *data)
    : data_(data),
      customers_(data->get_customers()),
      facilities_(data->get_facilities()),
      travel_time_(data->get_distances())
{
    totalTime = chrono::nanoseconds(0);
    n_times_1_ = n_times_2_ = calls_ = 0;

    num_facilities_ = data_->get_number_of_facilities();
    num_customers_ = data_->get_number_of_clients();

    sorted_tasks_agents_ = vector<vector<int>>(num_facilities_);
    start_y_ = vector<vector<uint8_t>>(num_facilities_, vector<uint8_t>(num_customers_, 0));
    is_task_assigned_1_ = vector<uint8_t>(num_customers_, 0);
    is_task_assigned_2_ = vector<uint8_t>(num_customers_, 0);

    start_obj_ = 0.0;

    // Initialize the Gurobi environment and model object
    try
    {
        env_ = make_unique<GRBEnv>();
        model_ = make_unique<GRBModel>(*env_);
    }
    catch (GRBException &e)
    {
        cout << "Gurobi exception during environment setup: " << e.getMessage() << endl;
        exit(1);
    }

    valid_arcs_1D_.assign(num_facilities_ * num_customers_, 1);
    valid_customers_per_fac_.resize(num_facilities_);
    valid_facilities_per_cust_.resize(num_customers_);

    for (int i = 0; i < num_facilities_; ++i)
    {
        for (int j = 0; j < num_customers_; ++j)
        {
            if (customers_[j].customer_demand_ > facilities_[i].facility_capacity_)
            {
                valid_arcs_1D_[i * num_customers_ + j] = 0;
            }
            else
            {
                // Populate Sparse Lists
                valid_customers_per_fac_[i].push_back(j);
                valid_facilities_per_cust_[j].push_back(i);
            }
        }
    }

    sort(alternatives_1_.begin(), alternatives_1_.end(),
         [&](pair<int, int> a, pair<int, int> b)
         {
             return (customers_[a.second].customer_profit_ - travel_time_[a.first * num_customers_ + a.second]) >
                    (customers_[b.second].customer_profit_ - travel_time_[b.first * num_customers_ + b.second]);
         });

    sort(alternatives_2_.begin(), alternatives_2_.end(),
         [&](pair<int, int> a, pair<int, int> b)
         {
             return (customers_[a.second].customer_profit_ - travel_time_[a.first * num_customers_ + a.second]) >
                    (customers_[b.second].customer_profit_ - travel_time_[b.first * num_customers_ + b.second]);
         });

    // Build the mathematical model and apply initial settings
    try
    {
        build();
        model_->set(GRB_IntParam_OutputFlag, 0);
    }
    catch (GRBException &e)
    {
        // This catches syntax or logic errors in the objective or constraints
        cout << "Gurobi exception during model building: " << e.getMessage() << endl;
        exit(1);
    }
}

MIPGUROBIGAP::~MIPGUROBIGAP() {}

int MIPGUROBIGAP::evaluate(FLP_Solution &solution)
{
    // --- Pass 'true' to use the LP Cache ---
    int assignment_profit = solveModel(solution, true);

    if (assignment_profit <= -INF_PENALTY)
        return -INF_PENALTY;

    // Net Profit = Profit - Cost
    return assignment_profit - solution.get_open_cost();
}

void MIPGUROBIGAP::start_heuristic(const std::vector<uint8_t> &open_facilities,
                                   const std::vector<uint8_t> &scenarios)
{

    fill(is_task_assigned_1_.begin(), is_task_assigned_1_.end(), 0);
    fill(start_y_.begin(), start_y_.end(), vector<uint8_t>(num_customers_, 0));
    int curret_capacity;
    int task_idx;

    for (int i = 0; i < num_facilities_; i++)
    {
        sorted_tasks_agents_[i] = vector<int>(num_customers_);
        iota(sorted_tasks_agents_[i].begin(), sorted_tasks_agents_[i].end(), 0);
        sort(sorted_tasks_agents_[i].begin(), sorted_tasks_agents_[i].end(),
             [&](int j, int k)
             {
                 // --- FIX: 1D Indexing ---
                 return ((customers_[j].customer_profit_ - travel_time_[i * num_customers_ + j]) /
                         customers_[j].customer_demand_) >
                        ((customers_[k].customer_profit_ - travel_time_[i * num_customers_ + k]) /
                         customers_[k].customer_demand_);
             });
    }
}

void MIPGUROBIGAP::build()
{
    assignment_vars_.resize(num_facilities_, vector<GRBVar>(num_customers_));

    // 1. Create all variables FIRST (Sparse Loop)
    for (int i = 0; i < num_facilities_; i++)
    {
        for (int j : valid_customers_per_fac_[i])
        {
            assignment_vars_[i][j] = model_->addVar(0.0, 1.0, 0.0, GRB_BINARY,
                                                    "y_" + to_string(i) + "_" + to_string(j));
        }
    }

    model_->update();

    // 3. Objective (Sparse Loop)
    GRBLinExpr objective = 0.0;
    for (int i = 0; i < num_facilities_; i++)
    {
        for (int j : valid_customers_per_fac_[i])
        {
            // Maximize Profit - Distance
            objective += (customers_[j].customer_profit_ - travel_time_[i * num_customers_ + j]) * assignment_vars_[i][j];
        }
    }
    model_->setObjective(objective, GRB_MAXIMIZE); // profit maximiezation

    // 4. Customer Assignment Constraints (Sparse Loop on facilities per customer)
    for (int j = 0; j < num_customers_; j++)
    {
        GRBLinExpr expr = 0.0;
        for (int i : valid_facilities_per_cust_[j])
        {
            expr += assignment_vars_[i][j];
        }
        model_->addConstr(expr == 1, "AssignCustomer_" + to_string(j));
    }

    // 5. Capacity Constraints (Sparse Loop)
    capacity_constraints_.resize(num_facilities_);
    for (int i = 0; i < num_facilities_; i++)
    {
        GRBLinExpr expr = 0.0;
        for (int j : valid_customers_per_fac_[i])
        {
            expr += customers_[j].customer_demand_ * assignment_vars_[i][j];
        }
        capacity_constraints_[i] = model_->addConstr(
            expr <= facilities_[i].facility_capacity_, "Capacity_" + to_string(i));
    }

    // 6. Cover Constraints (Sparse Loop)
    for (int i = 0; i < num_facilities_; i++)
    {
        vector<int> J_i;
        int sum_r = 0;
        for (int j : valid_customers_per_fac_[i])
        {
            J_i.push_back(j);
            sum_r += customers_[j].customer_demand_;

            if (sum_r > facilities_[i].facility_capacity_)
            {
                GRBLinExpr sum = 0.0;
                for (int jj : J_i)
                {
                    sum += assignment_vars_[i][jj];
                }
                model_->addConstr(sum <= (int)J_i.size() - 1, "CoverConstr_" + to_string(i));
                break;
            }
        }
    }

    // 7. Domain Constraints (Sparse Loop)
    y_domain_constraints_.resize(num_facilities_);
    for (int i = 0; i < num_facilities_; i++)
    {
        y_domain_constraints_[i].resize(num_customers_);
        for (int j : valid_customers_per_fac_[i])
        {
            y_domain_constraints_[i][j] = model_->addConstr(
                assignment_vars_[i][j] <= 1.0,
                "y_zero_if_closed_" + to_string(i) + "_" + to_string(j));
        }
    }
}

void MIPGUROBIGAP::update(const std::vector<uint8_t> &open_facilities,
                          const std::vector<uint8_t> &scenarios)
{
    for (int i = 0; i < num_facilities_; i++)
    {
        int rhs_y_domain = (1 - scenarios[i]) * open_facilities[i];
        int rhs = facilities_[i].facility_capacity_ * (1 - scenarios[i]) * open_facilities[i];

        // Sparse Loop
        for (int j : valid_customers_per_fac_[i])
        {
            y_domain_constraints_[i][j].set(GRB_DoubleAttr_RHS, rhs_y_domain);
        }
        capacity_constraints_[i].set(GRB_DoubleAttr_RHS, rhs);
    }
}

void MIPGUROBIGAP::extractSolution(FLP_Solution &solution)
{
    solution.unset_all_assignments();

    for (int i = 0; i < num_facilities_; ++i)
    {
        // Sparse Loop
        for (int j : valid_customers_per_fac_[i])
        {
            int val = assignment_vars_[i][j].get(GRB_DoubleAttr_X);
            if (val > 0.5)
            {
                solution.set_assignment(j, i);
            }
        }
    }
    solution.update();
}

int MIPGUROBIGAP::uncapacitated_upper_bound(FLP_Solution &solution)
{
    int uub_profit = 0;
    const std::vector<uint8_t> &open_facilities = solution.get_open_facilities();
    const std::vector<uint8_t> &scenarios = solution.get_scenarios();

    for (int j = 0; j < num_customers_; j++)
    {
        int max_assignment_profit = -INF_PENALTY;

        // Sparse Loop (Only check valid facilities for this customer)
        for (int i : valid_facilities_per_cust_[j])
        {
            if (open_facilities[i] && !scenarios[i])
            {
                // Core Profit Formula: Profit - Distance
                int current_profit = customers_[j].customer_profit_ - travel_time_[i * num_customers_ + j];
                if (current_profit > max_assignment_profit)
                {
                    max_assignment_profit = current_profit;
                }
            }
        }
        // If a customer cannot be assigned to ANY facility, this layout is invalid
        if (max_assignment_profit == -INF_PENALTY)
            return -INF_PENALTY;

        uub_profit += max_assignment_profit;
    }

    // Net Profit = Assignment Profit - Opening Costs
    return uub_profit - solution.get_open_cost();
}

void MIPGUROBIGAP::write_file(const std::vector<uint8_t> &open_facilities,
                              const std::vector<uint8_t> &scenarios)
{
    string file_name = "data/GAP/instance_gap" + to_string(calls_) + ".txt";
    ofstream file(file_name);
    file << num_facilities_ << " " << num_customers_ << endl;

    for (int i = 0; i < num_facilities_; i++)
    {
        file << facilities_[i].facility_capacity_ * open_facilities[i] * (1 - scenarios[i]) << endl;
    }

    for (int j = 0; j < num_customers_; j++)
    {
        file << customers_[j].customer_demand_ << endl;
    }

    for (int i = 0; i < num_facilities_; i++)
    {
        for (int j = 0; j < num_customers_; j++)
        {
            file << (customers_[j].customer_profit_ - travel_time_[i * num_customers_ + j]) << " ";
        }
        file << endl;
    }

    file.close();
}

int MIPGUROBIGAP::solveModel(FLP_Solution &solution, bool use_cache)
{
    const std::vector<uint8_t> &open_facilities = solution.get_open_facilities();
    const std::vector<uint8_t> &scenarios = solution.get_scenarios();
    uint64_t state_mask = 0;

    if (use_cache)
    {
        for (int i = 0; i < num_facilities_; ++i)
        {
            if (open_facilities[i] && !scenarios[i])
            {
                state_mask |= (1ULL << i);
            }
        }

        auto it = solve_cache_.find(state_mask);
        if (it != solve_cache_.end())
        {
            cache_hits_++;
            return it->second; // O(1) bypass!
        }
    }

    ++calls_;
    update(open_facilities, scenarios);
    model_->optimize();

    int objVal = -INF_PENALTY; // Use high negative penalty for failure
    if (model_->get(GRB_IntAttr_Status) == GRB_OPTIMAL)
    {
        objVal = model_->get(GRB_DoubleAttr_ObjVal);
    }

    if (use_cache && objVal != -INF_PENALTY)
    {
        solve_cache_[state_mask] = objVal;
    }

    return objVal;
}

void MIPGUROBIGAP::solve(FLP_Solution &solution)
{
    // --- Pass 'false' because we need Gurobi to generate the assignments ---
    int obj = solveModel(solution, false);

    if (obj > -INF_PENALTY) // if valid profit
    {
        extractSolution(solution);
    }
    else
    {
        solution.unset_all_assignments();
        solution.set_total_cost(obj);
    }
}

int MIPGUROBIGAP::pre_evaluate(FLP_Solution &solution)
{
    int value_1 = 0;
    int value_2 = 0;

    const std::vector<uint8_t> &open_facilities = solution.get_open_facilities();
    const std::vector<uint8_t> &scenarios = solution.get_scenarios();

    fill(is_task_assigned_1_.begin(), is_task_assigned_1_.end(), 0);
    fill(is_task_assigned_2_.begin(), is_task_assigned_2_.end(), 0);
    fill(loads_1_.begin(), loads_1_.end(), 0);
    fill(loads_2_.begin(), loads_2_.end(), 0);

    for (auto pair : alternatives_1_)
    {
        int facility = pair.first;
        int customer = pair.second;

        if (!is_task_assigned_1_[customer] && open_facilities[facility] &&
            !scenarios[facility] &&
            customers_[customer].customer_demand_ + loads_1_[facility] <= facilities_[facility].facility_capacity_)
        {
            // Accumulate proifig
            value_1 += (customers_[customer].customer_profit_ - travel_time_[facility * num_customers_ + customer]);
            is_task_assigned_1_[customer] = true;
            loads_1_[facility] += customers_[customer].customer_demand_;
        }
    }

    for (auto pair : alternatives_2_)
    {
        int facility = pair.first;
        int customer = pair.second;

        if (!is_task_assigned_2_[customer] && open_facilities[facility] &&
            !scenarios[facility] &&
            customers_[customer].customer_demand_ + loads_2_[facility] <= facilities_[facility].facility_capacity_)
        {
            value_2 += (customers_[customer].customer_profit_ - travel_time_[facility * num_customers_ + customer]);
            is_task_assigned_2_[customer] = true;
            loads_2_[facility] += customers_[customer].customer_demand_;
        }
    }

    for (int j = 0; j < num_customers_; j++)
    {
        if (!is_task_assigned_1_[j])
        {
            value_1 = -INF_PENALTY;
            break; // Stop immediately to stay within int limits
        }
    }
    for (int j = 0; j < num_customers_; j++)
    {
        if (!is_task_assigned_2_[j])
        {
            value_2 = -INF_PENALTY;
            break;
        }
    }

    if (value_1 > value_2)
        n_times_1_++;
    else if (value_2 > value_1)
        n_times_2_++;
    int heuristic_profit = max(value_1, value_2);

    if (heuristic_profit <= -INF_PENALTY)
        return -INF_PENALTY;
    // Net Profit = Assignment Profit - Open Cost
    return heuristic_profit - solution.get_open_cost();
}
