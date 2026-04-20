#include "moves/enumerate_scenarios.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

using namespace std;

EnumerateScenarios::EnumerateScenarios(FLP_Data *data, FLP_Ads *ads, MIPGUROBIGAP *solver)
    : ils::Move<EnumerateScenarios, FLP_Solution, MAX_MOVE_SIZE>("EnumerateScenarios"),
      data_(data),
      ads_(ads),
      solver_(solver),
      temporary_solution_(data)
{
}

ils::MoveInfo<MAX_MOVE_SIZE> EnumerateScenarios::search_impl(FLP_Solution &solution, bool (*improve_cmp)(double, double))
{

    int n = data_->get_number_of_facilities();
    int open_facilities = solution.get_facility_count();
    int budget = data_->get_budget();
    double p_eval, eval, best_eval = solution.get_total_cost();
    temporary_solution_.deep_copy(solution);

    ils::MoveInfo<MAX_MOVE_SIZE> move_info;
    move_info.has_move = false;
    for (int i = 0; i < MAX_MOVE_SIZE; ++i)
        move_info.val[i] = -1;

    ils::MoveInfo<MAX_MOVE_SIZE> best_move_info;
    best_move_info.has_move = false;
    for (int i = 0; i < MAX_MOVE_SIZE; ++i)
        best_move_info.val[i] = -1;

    vector<int> elements_to_open_facilities(open_facilities, -1);
    int j = 0;
    const std::vector<uint8_t> &open_flags = solution.get_open_facilities();
    for (int i = 0; i < n; ++i)
    {
        if (open_flags[i])
        {
            elements_to_open_facilities[j++] = i;
        }
    }

    vector<int> elements(n);
    for (int i = 0; i < n; ++i)
    {
        elements[i] = i;
    }

    int scenario_mask = (1 << budget) - 1;
    int count = 1;

    while (scenario_mask < (1 << open_facilities))
    {
        bitset<MAX_MOVE_SIZE> bits(scenario_mask);

        for (int i = 0; i < MAX_MOVE_SIZE; ++i)
            move_info.val[i] = -1;

        int k = 0;
        for (int i = 0; i < open_facilities; ++i)
        {
            if (bits[i])
            {
                move_info.val[k++] = elements_to_open_facilities[i];
            }
        }

        bool is_new_best = false;
        p_eval = pre_eval(move_info);

        if (improve_cmp(p_eval, best_eval))
        {
            eval = evaluate_impl(temporary_solution_, move_info);
            if (improve_cmp(eval, best_eval))
            {
                best_eval = eval;
                move_info.has_move = true;
                best_move_info = move_info;
                is_new_best = true;
                if (best_eval >= INF_PENALTY)
                    break;
            }
        }

        int current_mask = scenario_mask;
        int smallest = current_mask & -current_mask;
        int next_bit_pattern = current_mask + smallest;
        int new_bits = ((current_mask ^ next_bit_pattern) >> (__builtin_ctz(smallest) + 2)) | next_bit_pattern;
        scenario_mask = new_bits;
    }

    return best_move_info;
}

ils::MoveInfo<MAX_MOVE_SIZE> EnumerateScenarios::random_move_impl(FLP_Solution &solution)
{
    ils::MoveInfo<MAX_MOVE_SIZE> move_info;
    move_info.has_move = false;
    for (int i = 0; i < MAX_MOVE_SIZE; ++i)
        move_info.val[i] = -1;
    return move_info;
}

void EnumerateScenarios::apply_impl(FLP_Solution &solution, const ils::MoveInfo<MAX_MOVE_SIZE> &move_info)
{
    for (int i = 0; i < solution.get_scenarios().size(); i++)
    {
        solution.unset_scenario(i);
    }
    for (int i = 0; move_info.val[i] != -1; ++i)
    {
        int pos = move_info.val[i];
        solution.set_scenario(pos);
    }
    solver_->solve(solution);
}

double EnumerateScenarios::evaluate_impl(FLP_Solution &solution, const ils::MoveInfo<MAX_MOVE_SIZE> &move_info)
{

    for (int i = 0; i < temporary_solution_.get_scenarios().size(); i++)
    {
        temporary_solution_.unset_scenario(i);
    }

    for (int i = 0; move_info.val[i] != -1; ++i)
    {
        int pos = move_info.val[i];
        temporary_solution_.set_scenario(pos);
    }

    double eval = solver_->evaluate(temporary_solution_);

    return eval;
}

double EnumerateScenarios::pre_eval(const ils::MoveInfo<MAX_MOVE_SIZE> &move_info)
{

    for (int i = 0; i < temporary_solution_.get_scenarios().size(); i++)
    {
        temporary_solution_.unset_scenario(i);
    }

    for (int i = 0; move_info.val[i] != -1; ++i)
    {
        int pos = move_info.val[i];
        temporary_solution_.set_scenario(pos);
    }

    double eval = solver_->pre_evaluate(temporary_solution_);
    return eval;
}