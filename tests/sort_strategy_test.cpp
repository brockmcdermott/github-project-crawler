// T10 (R7): sort strategies and deterministic ties. See design.md §3.

#include "sort_strategy.h"
#include "sample_set.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace test_support;

namespace {

const std::vector<std::string> by_stars{
    "delta/rust", "alpha/cpp-a", "beta/cpp-b", "epsilon/no-lang", "gamma/cpp-below", "zeta/python"};
const std::vector<std::string> by_forks{
    "zeta/python", "beta/cpp-b", "alpha/cpp-a", "delta/rust", "epsilon/no-lang", "gamma/cpp-below"};
const std::vector<std::string> by_updated{
    "epsilon/no-lang", "gamma/cpp-below", "alpha/cpp-a", "beta/cpp-b", "delta/rust", "zeta/python"};

std::vector<Repository> sorted_with(const SortStrategy& strategy, std::vector<Repository> repositories)
{
    strategy.sort(repositories);
    return repositories;
}

void test_stars_order()
{
    expect_names(sorted_with(StarsSortStrategy{}, sample_set()), by_stars,
        "stars: descending, 5000-star tie ordered alpha, beta, epsilon");
}

void test_forks_order()
{
    expect_names(sorted_with(ForksSortStrategy{}, sample_set()), by_forks,
        "forks: descending, 300-fork tie ordered alpha before delta");
}

void test_updated_order()
{
    expect_names(sorted_with(UpdatedSortStrategy{}, sample_set()), by_updated,
        "updated: descending, shared timestamp ordered epsilon before gamma");
}

void test_owner_beats_name_and_name_breaks_same_owner()
{
    expect_names(sorted_with(StarsSortStrategy{}, tie_break_set()),
        {"gamma/x", "alpha/mid", "alpha/zeta", "beta/aaa", "delta/y"},
        "ties: owner first (alpha before beta), then name (mid before zeta)");
}

void test_input_order_does_not_matter()
{
    const StarsSortStrategy stars;
    const ForksSortStrategy forks;
    const UpdatedSortStrategy updated;
    const std::vector<std::pair<std::string, const SortStrategy*>> strategies{
        {"stars", &stars},
        {"forks", &forks},
        {"updated", &updated},
    };

    for (const auto& [label, strategy] : strategies) {
        const auto forward = names(sorted_with(*strategy, sample_set()));

        auto reversed = sample_set();
        std::reverse(reversed.begin(), reversed.end());
        expect(names(sorted_with(*strategy, reversed)) == forward,
            label + ": reversed input gives the same order");

        auto rotated = sample_set();
        std::rotate(rotated.begin(), rotated.begin() + 2, rotated.end());
        expect(names(sorted_with(*strategy, rotated)) == forward,
            label + ": rotated input gives the same order");
    }
}

void test_empty_and_single_element()
{
    expect(sorted_with(StarsSortStrategy{}, {}).empty(), "sorting an empty vector leaves it empty");

    const std::vector<Repository> one{sample_set().front()};
    expect_names(sorted_with(UpdatedSortStrategy{}, one), {"alpha/cpp-a"},
        "sorting one repository leaves it unchanged");
}

} // namespace

int main()
{
    run_test("test_stars_order", test_stars_order);
    run_test("test_forks_order", test_forks_order);
    run_test("test_updated_order", test_updated_order);
    run_test("test_owner_beats_name_and_name_breaks_same_owner",
        test_owner_beats_name_and_name_breaks_same_owner);
    run_test("test_input_order_does_not_matter", test_input_order_does_not_matter);
    run_test("test_empty_and_single_element", test_empty_and_single_element);
    return finish("sort strategy");
}
