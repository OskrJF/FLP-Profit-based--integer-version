#pragma once

#include <vector>
#include <algorithm>
#include <iostream>
#include <memory>
#include <iomanip>

class FLP_Data;
#include "flp_data.hpp"

class FLP_Solution
{
private:
    const FLP_Data *data_;
    std::vector<uint8_t> open_facilities_;
    std::vector<int> assignments_;
    std::vector<uint8_t> scenarios_;

    int total_cost_;
    int open_cost_;
    int profit_;
    int travel_cost_;
    int pruning_cutoff_;
    int facility_count_;
    int scenario_count_;

    std::vector<int> active_facility_ids_;
    std::vector<int> inactive_facility_ids_;

    size_t solution_hash_;

public:
    int get_pruning_cutoff() const { return pruning_cutoff_; }
    void set_pruning_cutoff(int cutoff) { pruning_cutoff_ = cutoff; }
    explicit FLP_Solution(const FLP_Data *data);
    FLP_Solution(const FLP_Data *data, std::vector<uint8_t> &open_facilities,
                 std::vector<uint8_t> &scenarios, std::vector<int> &assignments);
    FLP_Solution();
    FLP_Solution(const FLP_Solution &other) = default;

    std::unique_ptr<FLP_Solution> clone() const { return std::make_unique<FLP_Solution>(*this); }
    void deep_copy(const FLP_Solution &other);

    int get_total_cost() const { return total_cost_; }
    void set_total_cost(int cost) { total_cost_ = cost; }

    void print(std::ostream &os) const;
    void update();

    const std::vector<uint8_t> &get_open_facilities() const { return open_facilities_; }
    const std::vector<uint8_t> &get_scenarios() const { return scenarios_; }
    const std::vector<int> &get_assignments() const { return assignments_; }

    int get_number_of_facilities() const;

    // Facilities
    bool get_open_facility(int i) const { return open_facilities_[i]; }
    void set_open_facility(int i) { open_facilities_[i] = true; }
    void close_facility(int i) { open_facilities_[i] = false; }
    void unset_open_facility(int i) { open_facilities_[i] = false; }
    void swap_open_facilities(int i, int j) { std::swap(open_facilities_[i], open_facilities_[j]); }
    void increment_facility_count() { facility_count_++; }
    void decrement_facility_count() { facility_count_--; }

    // Scenarios
    bool get_scenario(int i) const { return scenarios_[i]; }
    void set_scenario(int i) { scenarios_[i] = true; }
    void unset_scenario(int i) { scenarios_[i] = false; }
    bool is_scenario(int i) const { return scenarios_[i]; }
    void swap_scenarios(int i, int j) { std::swap(scenarios_[i], scenarios_[j]); }
    void increment_scenario_count() { scenario_count_++; }
    void decrement_scenario_count() { scenario_count_--; }

    // Assignments
    void set_assignment(int client_id, int facility_id) { assignments_[client_id] = facility_id; }
    int get_assignment(int i) const { return assignments_[i]; }
    void unset_assignment(int i) { assignments_[i] = -1; }
    bool is_assigned(int i) const { return assignments_[i] != -1; }
    void unset_all_assignments();

    // Costs & Trackers
    int get_open_cost() const { return open_cost_; }
    int get_profit() const { return profit_; }
    int get_travel_cost() const { return travel_cost_; }

    void set_open_cost(int cost) { open_cost_ = cost; }
    void set_profit(int p) { profit_ = p; }
    void set_travel_cost(int cost) { travel_cost_ = cost; }

    int get_facility_count() const { return facility_count_; }
    int get_scenario_count() const { return scenario_count_; }
    int get_active_facility_id(int i) const { return active_facility_ids_[i]; }
    int get_inactive_facility_id(int i) const { return inactive_facility_ids_[i]; }

    void update_open_cost();
    void update_gap_cost();
    void update_total_cost();

    int eval_impl();

    size_t get_hash() const { return solution_hash_; }
    size_t compute_solution_hash();
};