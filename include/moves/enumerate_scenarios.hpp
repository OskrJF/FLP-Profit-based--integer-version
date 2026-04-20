#pragma once

#include "flp_data.hpp"
#include "flp_solution.hpp"
#include "evaluations/gurobi_mip_gap.hpp"
#include "ils/move/move.hpp"
#include "ils/move/move_info.hpp"
#include <bitset>
#include <vector>
#include "flp_ads.hpp"

class EnumerateScenarios : public ils::Move<EnumerateScenarios, FLP_Solution, MAX_MOVE_SIZE> {
private:
    FLP_Data* data_;
    MIPGUROBIGAP* solver_;
    FLP_Solution temporary_solution_;
    FLP_Ads* ads_;
    

public:
    EnumerateScenarios(FLP_Data* data, FLP_Ads* ads, MIPGUROBIGAP* solver);

    ils::MoveInfo<MAX_MOVE_SIZE> search_impl(FLP_Solution& solution, bool (*improve_cmp)(double, double));
    void apply_impl(FLP_Solution& solution, const ils::MoveInfo<MAX_MOVE_SIZE>& move_info);
    double evaluate_impl(FLP_Solution& solution, const ils::MoveInfo<MAX_MOVE_SIZE>& move_info);
    ils::MoveInfo<MAX_MOVE_SIZE> random_move_impl(FLP_Solution& solution);
    
    double pre_eval(const ils::MoveInfo<MAX_MOVE_SIZE>& move_info);
};
