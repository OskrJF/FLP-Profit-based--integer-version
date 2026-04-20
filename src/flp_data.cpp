#include "flp_data.hpp"
#include <iomanip>
#include <stdexcept>

using namespace std;

ostream &operator<<(ostream &os, const Facility &f)
{
    os << "Facility: (" << f.facility_id_ << ", cost: " << fixed << setprecision(2)
       << f.facility_opening_cost_ << ", capacity: " << fixed << setprecision(2) << f.facility_capacity_
       << ")";
    return os;
}

ostream &operator<<(ostream &os, const Customer &c)
{
    os << "Customer: (" << c.customer_id_ << ", demand: " << fixed << setprecision(2)
       << c.customer_demand_ << ", profit: " << fixed << setprecision(2) << c.customer_profit_
       << ")";
    return os;
}

void FLP_Data::instantiate_data(string file_path, bool int_values)
{
    ifstream file(file_path);
    if (!file.is_open())
    {
        throw runtime_error("Unable to open file: " + file_path);
    }

    file >> number_of_facilities_ >> number_of_clients_;

    // 1. Read safely as double, instantly cast to int
    facilities_.reserve(number_of_facilities_);
    for (int i = 0; i < number_of_facilities_; ++i)
    {
        double cost_raw, capacity_raw;
        file >> cost_raw >> capacity_raw;
        facilities_.emplace_back(i, static_cast<int>(std::round(cost_raw)), static_cast<int>(std::round(capacity_raw)));
    }

    // 2. Read customers safely
    customers_.reserve(number_of_clients_);
    for (int j = 0; j < number_of_clients_; ++j)
    {
        double demand_raw;
        file >> demand_raw;
        customers_.emplace_back(j, static_cast<int>(std::round(demand_raw)), 0);
    }

    // 3. Read distances safely
    distances_.assign(number_of_facilities_ * number_of_clients_, 0);
    double dist_raw;
    for (int i = 0; i < number_of_facilities_; ++i)
    {
        for (int j = 0; j < number_of_clients_; ++j)
        {
            file >> dist_raw;
            // 1D Indexing with scaling
            distances_[i * number_of_clients_ + j] = static_cast<int>(std::round(dist_raw * customers_[j].customer_demand_));
        }
    }

    // 4. Calculate Medians (Now purely integer math)
    for (int j = 0; j < number_of_clients_; ++j)
    {
        vector<int> column_distances;
        column_distances.reserve(number_of_facilities_);

        for (int i = 0; i < number_of_facilities_; ++i)
        {
            column_distances.push_back(distances_[i * number_of_clients_ + j]);
        }
        sort(column_distances.begin(), column_distances.end());
        int median = column_distances[number_of_facilities_ / 2];
        customers_[j].customer_profit_ = 4 * median;
    }

    // Note: Since we natively parsed everything to ints,
    // the old `if (int_values)` block is completely obsolete and removed.

    file.close();
}

ostream &FLP_Data::print(ostream &os)
{
    os << "Number of facilities: " << number_of_facilities_ << "\n";
    os << "Number of customers: " << number_of_clients_ << "\n";
    os << "Facilities:\n";
    for (const auto &facility : facilities_)
    {
        os << facility << "\n";
    }
    os << "Customers:\n";
    for (const auto &customer : customers_)
    {
        os << customer << "\n";
    }

    int max_total_profit = 0;
    for (int j = 0; j < number_of_clients_; ++j)
    {
        max_total_profit += customers_[j].customer_profit_;
    }

    os << "Maximum total profit: " << max_total_profit << "\n";

    return os;
}
