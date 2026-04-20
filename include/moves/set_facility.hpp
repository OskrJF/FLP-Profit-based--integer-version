#pragma once

#include "flp_data.hpp"
#include "flp_ads.hpp"
#include "flp_solution.hpp"
#include "evaluations/gurobi_mip_gap.hpp"
#include <ils/local_search.hpp>
#include <ils/move/move.hpp>
#include <ils/move/move_info.hpp>
#include <vector>
#include <unordered_map>

class SetFacility : public ils::Move<SetFacility, FLP_Solution, 1>
{
public:
    using MoveInfoType = ils::MoveInfo<1>;

    SetFacility(FLP_Data *data, FLP_Ads *ads,
                ils::LocalSearch<FLP_Solution, FLP_Data> *ls_scenarios,
                MIPGUROBIGAP *solver);

    MoveInfoType search_impl(FLP_Solution &solution, bool (*improve_cmp)(double, double));
    void apply_impl(FLP_Solution &solution, const MoveInfoType &move_info);
    int evaluate_impl(FLP_Solution &solution, const MoveInfoType &move_info, int best_eval_so_far);
    MoveInfoType random_move_impl(FLP_Solution &solution);

private:
    FLP_Data *data_;
    FLP_Ads *ads_;
    MIPGUROBIGAP *solver_;
    ils::LocalSearch<FLP_Solution, FLP_Data> *local_search_scenarios_;
    FLP_Solution temporary_solution_;
    std::vector<int> worst_scenario_ids_;
    std::unordered_map<size_t, std::vector<int>> scenario_cache_;
};