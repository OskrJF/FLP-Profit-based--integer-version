#pragma once

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#define INF_PENALTY 1000000000
#define MAX_MOVE_SIZE 100 // capacity of the ils::MoveInfo buffer

struct Facility
{
    int facility_id_;
    int facility_opening_cost_;
    int facility_capacity_;

    Facility(int facility_id, int facility_opening_cost, int facility_capacity)
        : facility_id_(facility_id),
          facility_opening_cost_(facility_opening_cost),
          facility_capacity_(facility_capacity) {}
};

// Facility functions
inline int get_id(Facility facility) { return facility.facility_id_; }
inline int get_cost(Facility facility) { return facility.facility_opening_cost_; }
inline int get_capacity(Facility facility) { return facility.facility_capacity_; }
std::ostream &operator<<(std::ostream &os, const Facility &f);

struct Customer
{
    int customer_id_;
    int customer_demand_;
    int customer_profit_;

    Customer(int customer_id, int customer_demand, int customer_profit)
        : customer_id_(customer_id),
          customer_demand_(customer_demand),
          customer_profit_(customer_profit) {}
};

// Customer functions
inline int get_id(Customer customer) { return customer.customer_id_; }
inline int get_demand(Customer customer) { return customer.customer_demand_; }
inline int get_profit(Customer customer) { return customer.customer_profit_; }
std::ostream &operator<<(std::ostream &os, const Customer &c);

class FLP_Data
{
private:
    int number_of_facilities_;
    int number_of_clients_;
    std::vector<Facility> facilities_;
    std::vector<Customer> customers_;
    std::vector<int> distances_;
    int budget_;

public:
    FLP_Data() = default;
    ~FLP_Data() = default;

    void instantiate_data(std::string file_path, bool int_values = false);
    std::ostream &print(std::ostream &os);

    // Added 'const' to all getters to fix the compilation error
    int get_number_of_facilities() const { return number_of_facilities_; }
    int get_number_of_clients() const { return number_of_clients_; }
    int get_budget() const { return budget_; }
    void set_budget(int new_budget) { budget_ = new_budget; }

    const std::vector<Facility> &get_facilities() const { return facilities_; }
    const std::vector<Customer> &get_customers() const { return customers_; }
    const std::vector<int> &get_distances() const { return distances_; }

    const Facility &get_facility(int i) const { return facilities_[i]; }
    const Customer &get_customer(int i) const { return customers_[i]; }
    int get_distance(int i, int j) const { return distances_[i * number_of_clients_ + j]; }

    void set_number_of_clients(int number_of_clients) { number_of_clients_ = number_of_clients; }
    void set_number_of_facilities(int number_of_facilities) { number_of_facilities_ = number_of_facilities; }
};