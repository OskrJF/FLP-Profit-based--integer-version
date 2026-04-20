#include "moves/relocate_scenarios.hpp"
#include <ils/utils/comparisons.hpp>
#include <algorithm> // For std::swap

RelocateScenarios::RelocateScenarios(FLP_Data *data, FLP_Ads *ads, MIPGUROBIGAP *solver)
    : ils::Move<RelocateScenarios, FLP_Solution, 2>("RelocateScenarios"),
      data_(data),
      ads_(ads),
      solver_(solver),
      temporary_solution_(data) {}

RelocateScenarios::MoveInfoType RelocateScenarios::search_impl(FLP_Solution &solution, bool (*improve_cmp)(double, double))
{
    int n = data_->get_number_of_facilities();
    int p_eval, eval, best_eval = solution.get_total_cost();
    temporary_solution_.deep_copy(solution);
    int planner_cutoff = solution.get_pruning_cutoff();

    MoveInfoType move_info, best_move_info;
    best_move_info.has_move = false;

    for (int i = 0; i < n; ++i)
    {
        if (solution.get_scenarios()[i])
        {
            move_info.pos[0] = i;
            move_info.val[0] = true;

            for (int j = 0; j < n; ++j)
            {
                if (solution.get_open_facilities()[j] && !solution.get_scenarios()[j])
                {
                    move_info.pos[1] = j;
                    move_info.val[1] = false;

                    p_eval = pre_eval(move_info);

                    if (improve_cmp(p_eval, best_eval))
                    {
                        eval = evaluate_impl(temporary_solution_, move_info);

                        if (improve_cmp(eval, best_eval)) // improve_cmp should be configured as MAX for the adversary
                        {
                            best_eval = eval;
                            move_info.has_move = true;
                            best_move_info = move_info;
                        }

                        // --- INVERTED KILL SWITCH EXIT ---
                        // If the Adversary found an attack that pushes the cost above the Planner's threshold,
                        // stop searching. The Planner will throw this layout away.
                        if (best_eval >= planner_cutoff - 1e-5)
                        {
                            return best_move_info;
                        }
                    }
                }
            }
        }
    }
    return best_move_info;
}

RelocateScenarios::MoveInfoType RelocateScenarios::random_move_impl(FLP_Solution &solution)
{
    int n = data_->get_number_of_facilities();
    MoveInfoType move_info;

    if (solution.get_scenario_count() == 0 ||
        solution.get_scenario_count() == n)
    {
        move_info.has_move = false;
        return move_info;
    }

    int i = rand() % n;
    int j = rand() % n;
    while (solution.get_scenarios()[i] == solution.get_scenarios()[j])
    {
        j = rand() % n;
    }

    move_info.pos[0] = i;
    move_info.val[0] = solution.get_scenarios()[i];
    move_info.pos[1] = j;
    move_info.val[1] = solution.get_scenarios()[j];
    move_info.has_move = true;
    return move_info;
}

void RelocateScenarios::apply_impl(FLP_Solution &sol, const MoveInfoType &move_info)
{
    int pos_1 = move_info.pos[0];
    int pos_2 = move_info.pos[1];

    bool temp = sol.get_scenarios()[pos_1];
    if (sol.get_scenarios()[pos_2])
        sol.set_scenario(pos_1);
    else
        sol.unset_scenario(pos_1);
    if (temp)
        sol.set_scenario(pos_2);
    else
        sol.unset_scenario(pos_2);

    sol.update();
    solver_->solve(sol);
}

int RelocateScenarios::evaluate_impl(FLP_Solution &temporary_solution, const MoveInfoType &move_info)
{
    int pos_1 = move_info.pos[0];
    int pos_2 = move_info.pos[1];

    temporary_solution.swap_scenarios(pos_1, pos_2);
    temporary_solution.update();

    int ulb = solver_->uncapacitated_lower_bound(temporary_solution);
    int planner_cutoff = temporary_solution.get_pruning_cutoff();

    // --- INVERTED KILL SWITCH ---
    // If the minimum possible cost (ULB) is already worse (higher) than the Planner's threshold,
    // Gurobi's capacity constraints will only make the cost even higher. The layout is dead!
    if (ulb >= planner_cutoff)
    {
        temporary_solution.swap_scenarios(pos_1, pos_2); // Undo
        return ulb;
    }

    int eval = solver_->evaluate(temporary_solution);
    temporary_solution.swap_scenarios(pos_1, pos_2); // Undo

    return eval;
}

int RelocateScenarios::pre_eval(const MoveInfoType &move_info)
{
    int pos_1 = move_info.pos[0];
    int pos_2 = move_info.pos[1];

    bool temp1 = temporary_solution_.get_scenarios()[pos_1];
    if (temporary_solution_.get_scenarios()[pos_2])
        temporary_solution_.set_scenario(pos_1);
    else
        temporary_solution_.unset_scenario(pos_1);
    if (temp1)
        temporary_solution_.set_scenario(pos_2);
    else
        temporary_solution_.unset_scenario(pos_2);

    int eval = solver_->pre_evaluate(temporary_solution_);

    bool temp2 = temporary_solution_.get_scenarios()[pos_1];
    if (temporary_solution_.get_scenarios()[pos_2])
        temporary_solution_.set_scenario(pos_1);
    else
        temporary_solution_.unset_scenario(pos_1);
    if (temp2)
        temporary_solution_.set_scenario(pos_2);
    else
        temporary_solution_.unset_scenario(pos_2);

    return eval;
}