// T9 (R6) filtering and T11 (R8) top N for RepositoryAnalyzer. See design.md §3.
// Uses sample set S from sample_set.h; S is loaded in the order
// alpha, beta, gamma, delta, epsilon, zeta.

#include "repository_analyzer_v2.h"
#include "sample_set.h"
#include "test_support.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace test_support;

namespace {

const RepositoryAnalyzer analyzer;
const StarsSortStrategy by_stars;

AnalysisOptions options_with(std::uint64_t min_stars, std::string language, std::size_t top_n = 100)
{
    AnalysisOptions options;
    options.min_stars = min_stars;
    options.language = std::move(language);
    options.top_n = top_n;
    return options;
}

// Records what it was asked to sort, then reverses it. Lets the tests see
// exactly when sorting happens relative to filtering and top N.
class RecordingStrategy final : public SortStrategy {
public:
    void sort(std::vector<Repository>& repositories) const override
    {
        ++calls;
        received = repositories;
        std::reverse(repositories.begin(), repositories.end());
    }

    mutable int calls = 0;
    mutable std::vector<Repository> received;
};

// ---- T9: filtering ----

void test_min_stars_is_inclusive()
{
    expect_names(analyzer.analyze(sample_set(), options_with(5000, ""), by_stars),
        {"delta/rust", "alpha/cpp-a", "beta/cpp-b", "epsilon/no-lang"},
        "T9a: 5000-star repositories kept, 4999 excluded, empty language allowed");
}

void test_language_is_exact_match()
{
    expect_names(analyzer.analyze(sample_set(), options_with(0, "C++"), by_stars),
        {"alpha/cpp-a", "beta/cpp-b", "gamma/cpp-below"},
        "T9b: only exact C++ matches are kept");
}

void test_both_filters_together()
{
    expect_names(analyzer.analyze(sample_set(), options_with(5000, "C++"), by_stars),
        {"alpha/cpp-a", "beta/cpp-b"},
        "T9c: only repositories passing both filters");
}

void test_language_is_case_sensitive()
{
    expect(analyzer.analyze(sample_set(), options_with(0, "c++"), by_stars).empty(),
        "T9d: \"c++\" does not match \"C++\"");
}

void test_no_matches_is_empty_not_error()
{
    expect(analyzer.analyze(sample_set(), options_with(1000000, ""), by_stars).empty(),
        "T9e: a threshold nobody meets returns an empty vector");
}

// ---- T11: top N ----

void test_top_n_fewer_equal_more()
{
    // min 4999 leaves five: delta, alpha, beta, epsilon, gamma (by stars)
    expect_names(analyzer.analyze(sample_set(), options_with(4999, "", 3), by_stars),
        {"delta/rust", "alpha/cpp-a", "beta/cpp-b"},
        "T11: N=3 returns the first three sorted values");
    expect(analyzer.analyze(sample_set(), options_with(4999, "", 5), by_stars).size() == 5,
        "T11: N=5 returns all five");
    expect(analyzer.analyze(sample_set(), options_with(4999, "", 8), by_stars).size() == 5,
        "T11: N=8 returns all five without padding");
}

void test_top_n_on_empty_input()
{
    expect(analyzer.analyze({}, options_with(0, "", 10), by_stars).empty(),
        "T11: empty input returns empty output");
}

void test_top_n_happens_after_sort()
{
    // The first three *loaded* are alpha, beta, gamma; the three highest are
    // delta, alpha, beta.
    expect_names(analyzer.analyze(sample_set(), options_with(0, "", 3), by_stars),
        {"delta/rust", "alpha/cpp-a", "beta/cpp-b"},
        "T11: top N keeps the highest values, not the first loaded");
}

// ---- Delegation and ordering of the three steps ----

void test_strategy_sees_filtered_values_and_top_n_comes_last()
{
    const RecordingStrategy strategy;
    const auto result = analyzer.analyze(sample_set(), options_with(5000, "", 2), strategy);

    expect(strategy.calls == 1, "strategy is called exactly once");
    expect_names(strategy.received,
        {"alpha/cpp-a", "beta/cpp-b", "delta/rust", "epsilon/no-lang"},
        "strategy receives the filtered values (filter before sort), not truncated yet");
    expect_names(result, {"epsilon/no-lang", "delta/rust"},
        "top N is taken from the strategy's output (sort before top N)");
}

void test_input_is_not_modified()
{
    const auto loaded = sample_set();
    const auto before = names(loaded);
    analyzer.analyze(loaded, options_with(5000, "", 2), by_stars);
    expect(names(loaded) == before, "analyze leaves the loaded vector untouched");
}

} // namespace

int main()
{
    run_test("test_min_stars_is_inclusive", test_min_stars_is_inclusive);
    run_test("test_language_is_exact_match", test_language_is_exact_match);
    run_test("test_both_filters_together", test_both_filters_together);
    run_test("test_language_is_case_sensitive", test_language_is_case_sensitive);
    run_test("test_no_matches_is_empty_not_error", test_no_matches_is_empty_not_error);
    run_test("test_top_n_fewer_equal_more", test_top_n_fewer_equal_more);
    run_test("test_top_n_on_empty_input", test_top_n_on_empty_input);
    run_test("test_top_n_happens_after_sort", test_top_n_happens_after_sort);
    run_test("test_strategy_sees_filtered_values_and_top_n_comes_last",
        test_strategy_sees_filtered_values_and_top_n_comes_last);
    run_test("test_input_is_not_modified", test_input_is_not_modified);
    return finish("repository analyzer");
}
