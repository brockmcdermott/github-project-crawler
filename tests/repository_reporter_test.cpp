// RepositoryReporter (R4, R9). Ported from tests/reporter_test.cpp to the new class.

#include "repository_reporter.h"
#include "sample_set.h"
#include "test_support.h"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace test_support;

namespace {

std::string rows_text(const std::vector<Repository>& repositories)
{
    std::ostringstream out;
    const RepositoryReporter reporter(out);
    reporter.print_rows(repositories);
    return out.str();
}

std::string summary_text(const AnalysisOptions& options, std::size_t loaded, std::size_t selected)
{
    std::ostringstream out;
    const RepositoryReporter reporter(out);
    reporter.print_summary(options, loaded, selected);
    return out.str();
}

void test_row_has_required_fields()
{
    const auto text = rows_text({make_repository("zed", "alpha", 5000, 812, "C++", "2026-01-02T00:00:00Z")});
    expect(contains(text, "zed/alpha"), "row shows owner/name");
    expect(contains(text, "5000"), "row shows stars");
    expect(contains(text, "812"), "row shows forks");
    expect(contains(text, "C++"), "row shows language");
    expect(contains(text, "2026-01-02T00:00:00Z"), "row shows update time");
}

void test_rows_keep_input_order()
{
    const auto text = rows_text({
        make_repository("zed", "alpha", 5, 1, "C", "t"),
        make_repository("amy", "beta", 4, 1, "C", "t"),
        make_repository("bob", "gamma", 3, 1, "C", "t"),
    });
    expect_in_order(text, {"zed/alpha", "amy/beta", "bob/gamma"},
        "rows are printed in the given order, not re-sorted");
}

void test_rows_are_numbered()
{
    const auto text = rows_text({
        make_repository("a", "one", 1, 1, "C", "t"),
        make_repository("a", "two", 1, 1, "C", "t"),
    });
    expect_in_order(text, {"1.", "a/one", "2.", "a/two"}, "rows are numbered from 1");
}

void test_one_line_per_repository()
{
    const auto text = rows_text({
        make_repository("a", "1", 1, 1, "C", "t"),
        make_repository("a", "2", 1, 1, "C", "t"),
        make_repository("a", "3", 1, 1, "C", "t"),
    });
    expect(std::count(text.begin(), text.end(), '\n') == 3, "each repository gets exactly one line");
}

void test_empty_language_prints_none()
{
    expect(contains(rows_text({make_repository("amy", "beta", 1, 1, "", "t")}), "(none)"),
        "empty language is displayed as (none)");
}

void test_empty_selection_prints_no_rows()
{
    expect(rows_text({}).empty(), "empty selection prints no rows");
}

void test_summary_shows_all_run_details()
{
    AnalysisOptions options;
    options.input_path = "data.json";
    options.output_path = "out.json";
    options.min_stars = 1000;
    options.language = "C++";
    options.sort_key = "forks";
    options.top_n = 7;

    const auto text = summary_text(options, 100, 3);
    expect(contains(text, "data.json"), "summary shows dataset path");
    expect(contains(text, "Repositories loaded: 100"), "summary shows loaded count");
    expect(contains(text, "stars >= 1000"), "summary shows minimum stars");
    expect(contains(text, "Language: C++"), "summary shows language filter");
    expect(contains(text, "Sort: forks"), "summary shows sort key");
    expect(contains(text, "Top N: 7"), "summary shows top N");
    expect(contains(text, "Repositories Selected: 3"), "summary shows selected count");
    expect(contains(text, "out.json"), "summary shows output path");
}

void test_summary_empty_language_means_any()
{
    expect(contains(summary_text(AnalysisOptions{}, 1, 1), "Language: any"),
        "empty language filter is shown as any");
}

void test_writes_only_to_injected_stream()
{
    std::ostringstream first;
    std::ostringstream second;
    const RepositoryReporter reporter(first);
    reporter.print_rows({make_repository("amy", "beta", 9, 2, "Go", "t")});
    expect(contains(first.str(), "amy/beta"), "reporter writes to the stream it was given");
    expect(second.str().empty(), "reporter writes nowhere else");
}

} // namespace

int main()
{
    run_test("test_row_has_required_fields", test_row_has_required_fields);
    run_test("test_rows_keep_input_order", test_rows_keep_input_order);
    run_test("test_rows_are_numbered", test_rows_are_numbered);
    run_test("test_one_line_per_repository", test_one_line_per_repository);
    run_test("test_empty_language_prints_none", test_empty_language_prints_none);
    run_test("test_empty_selection_prints_no_rows", test_empty_selection_prints_no_rows);
    run_test("test_summary_shows_all_run_details", test_summary_shows_all_run_details);
    run_test("test_summary_empty_language_means_any", test_summary_empty_language_means_any);
    run_test("test_writes_only_to_injected_stream", test_writes_only_to_injected_stream);
    return finish("repository reporter");
}
