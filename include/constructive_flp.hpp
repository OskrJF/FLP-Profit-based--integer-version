#pragma once

#include "flp_data.hpp"
#include "flp_solution.hpp"
#include "flp_ads.hpp"
#include "evaluations/gurobi_mip_gap.hpp"
#include <ils/local_search.hpp>
#include <ils/move/move.hpp>
#include <ils/move/move_info.hpp>
#include <vector>

class FLP_Constructive : public ils::Move<FLP_Constructive, FLP_Solution, 1> {
public:
    using MoveInfoType = typename ils::Move<FLP_Constructive, FLP_Solution, 1>::MoveInfoType;

    FLP_Constructive(FLP_Data* data, FLP_Ads* ads,
                     ils::LocalSearch<FLP_Solution, FLP_Data>* ls_scenarios, 
                     MIPGUROBIGAP* solver);

    MoveInfoType search_impl(FLP_Solution& solution, bool (*improve_cmp)(double, double));
    void apply_impl(FLP_Solution& solution, const MoveInfoType& move_info);
    double evaluate_impl(FLP_Solution& solution, const MoveInfoType& move_info);
    MoveInfoType random_move_impl(FLP_Solution& solution);

private:
    FLP_Data* data_;
    FLP_Ads* ads_;
    ils::LocalSearch<FLP_Solution, FLP_Data>* ls_scenarios_;
    MIPGUROBIGAP* solver_;
    FLP_Solution temporary_solution_; 

    void sort_facilities_idx(const std::vector<Facility>& facilities, std::vector<int>& indices);
    void custom_shuffle(std::vector<int>& indices);
    int biased_random_selection(std::vector<int>& vec);
    void open_n_facilities(std::vector<bool>& open_facilities, std::vector<int>& indices, int alpha);
    void random_scenarios(std::vector<bool>& scenarios, std::vector<int>& indices, int budget);
    void my_shuffle(std::vector<int>& vec, size_t k);
};
