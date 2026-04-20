#pragma once

#include <ils/move/move.hpp>
#include "flp_data.hpp"
#include "flp_solution.hpp"
#include "flp_ads.hpp"
#include "evaluations/gurobi_mip_gap.hpp"

class RelocateScenarios : public ils::Move<RelocateScenarios, FLP_Solution, 2>
{
public:
    using MoveInfoType = typename ils::Move<RelocateScenarios, FLP_Solution, 2>::MoveInfoType;

    RelocateScenarios(FLP_Data *data, FLP_Ads *ads, MIPGUROBIGAP *solver);

    MoveInfoType search_impl(FLP_Solution &solution, bool (*improve_cmp)(double, double));
    MoveInfoType random_move_impl(FLP_Solution &solution);
    void apply_impl(FLP_Solution &solution, const MoveInfoType &move_info);
    int evaluate_impl(FLP_Solution &solution, const MoveInfoType &move_info);
    int get_pruning_cutoff();
    int pre_eval(const MoveInfoType &move_info);

private:
    FLP_Data *data_;
    MIPGUROBIGAP *solver_;
    FLP_Solution temporary_solution_;
    FLP_Ads *ads_;
};
