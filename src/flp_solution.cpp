#include "flp_solution.hpp"
#include "flp_data.hpp"
#include <limits>
#include <functional>

FLP_Solution::FLP_Solution(const FLP_Data *data) : data_(data)
{
    total_cost_ = -INF_PENALTY;
    open_cost_ = 0.0;
    travel_cost_ = 0.0;
    facility_count_ = 0;
    scenario_count_ = 0;
    pruning_cutoff_ = -INF_PENALTY;

    if (data_ != nullptr)
    {
        int n = data_->get_number_of_facilities();
        int m = data_->get_number_of_clients();

        open_facilities_.assign(n, 0);
        assignments_.assign(m, -1);
        scenarios_.assign(n, false);
        active_facility_ids_.assign(n, -1);
        inactive_facility_ids_.assign(n, -1);
    }
}

FLP_Solution::FLP_Solution(const FLP_Data *data, std::vector<uint8_t> &open_facilities,
                           std::vector<uint8_t> &scenarios, std::vector<int> &assignments)
    : data_(data), open_facilities_(open_facilities),
      assignments_(assignments), scenarios_(scenarios)
{

    int n = data_->get_number_of_facilities();
    active_facility_ids_.assign(n, -1);
    inactive_facility_ids_.assign(n, -1);

    total_cost_ = 0.0;
    open_cost_ = 0.0;
    travel_cost_ = 0.0;
    facility_count_ = 0;
    scenario_count_ = 0;
    update();
}

FLP_Solution::FLP_Solution() : data_(nullptr)
{
    total_cost_ = -1e9;
    open_cost_ = 0.0;
    travel_cost_ = 0.0;
    facility_count_ = 0;
    scenario_count_ = 0;
}

int FLP_Solution::get_number_of_facilities() const
{
    return data_->get_number_of_facilities();
}

void FLP_Solution::unset_all_assignments()
{
    if (data_)
    {
        assignments_.assign(data_->get_number_of_clients(), -1);
    }
}

void FLP_Solution::deep_copy(const FLP_Solution &solution)
{
    facility_count_ = 0;
    scenario_count_ = 0;

    for (int i = 0; i < data_->get_number_of_facilities(); i++)
    {
        open_facilities_[i] = solution.get_open_facility(i);
        facility_count_ += open_facilities_[i];
        scenarios_[i] = solution.get_scenario(i);
        scenario_count_ += scenarios_[i];
        active_facility_ids_[i] = solution.get_active_facility_id(i);
        inactive_facility_ids_[i] = solution.get_inactive_facility_id(i);
    }

    for (int j = 0; j < data_->get_number_of_clients(); j++)
    {
        assignments_[j] = solution.get_assignment(j);
    }

    total_cost_ = solution.get_total_cost();
    open_cost_ = solution.get_open_cost();
    profit_ = solution.get_profit();
    travel_cost_ = solution.get_travel_cost();
    solution_hash_ = solution.get_hash();
}

void FLP_Solution::update()
{
    update_open_cost();
    update_gap_cost();
    update_total_cost();
    this->solution_hash_ = compute_solution_hash();
}

void FLP_Solution::update_open_cost()
{
    open_cost_ = 0.0;
    facility_count_ = 0;
    int open_idx = 0, close_idx = 0;

    for (int i = 0; i < data_->get_number_of_facilities(); i++)
    {
        if (open_facilities_[i])
        {
            open_cost_ += data_->get_facility(i).facility_opening_cost_;
            facility_count_++;
            active_facility_ids_[open_idx++] = i;
        }
        else
        {
            inactive_facility_ids_[close_idx++] = i;
        }
    }
}

void FLP_Solution::update_gap_cost()
{
    profit_ = 0.0;
    travel_cost_ = 0.0;
    scenario_count_ = 0;

    for (int i = 0; i < data_->get_number_of_facilities(); i++)
    {
        if (scenarios_[i])
        {
            scenario_count_++;
        }
    }

    for (int j = 0; j < data_->get_number_of_clients(); j++)
    {
        if (is_assigned(j))
        {
            int assigned_fac = get_assignment(j);
            int dist = data_->get_distance(assigned_fac, j);

            travel_cost_ += dist;
            // Accumulate the core profit: Customer Profit - Travel Distance
            profit_ += data_->get_customer(j).customer_profit_ - dist;
        }
    }
}

size_t FLP_Solution::compute_solution_hash()
{
    std::hash<int> hasher;
    size_t hash_value = 0;

    for (const auto &element : open_facilities_)
    {
        hash_value ^= hasher(element) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
    }

    return hash_value;
}

void FLP_Solution::update_total_cost()
{
    // total_cost_ here represents Net Profit
    total_cost_ = profit_ - open_cost_;
}

void FLP_Solution::print(std::ostream &os) const
{
    os << "Net Profit: " << std::fixed << std::setprecision(2) << total_cost_;

    // os << " | Facilities: [";
    // for (size_t i = 0; i < open_facilities_.size(); ++i) {
    //     if (open_facilities_[i]) {
    //         os << i << " ";
    //     }
    // }
    // os << "] ";

    // os << " | Scenarios: [";
    // for (int i = 0; i < (int)scenarios_.size(); ++i) {
    //     if (scenarios_[i]) {
    //         os << i << " ";
    //     }
    // }
    // os << "]\n";
}

int FLP_Solution::eval_impl()
{
    this->update();
    return this->total_cost_;
}