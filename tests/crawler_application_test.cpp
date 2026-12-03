// CrawlerApplication workflow tests (design.md §3): T1(e) and T2 through run(),
// T3, T4, T8 through run(), T12, T13 and T14(a). Everything uses the fakes in
// fakes.h: no network, no files.
//
// The parts of T12/T13/T14 that need the real JsonRepositoryExporter (Tree B)
// belong to Integration, along with T15-T17.

#include "crawler_application.h"
#include "fakes.h"
#include "sample_set.h"
#include "test_support.h"

#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using namespace test_support;

namespace {

// One application wired to fresh fakes and captured streams.
struct Harness {
    SourceScript source;
    ExportRecord exported;
    std::ostringstream out;
    std::ostringstream err;
    CrawlerApplication app{fake_factory(source), std::make_unique<RecordingExporter>(exported), out, err};

    int run(const std::vector<std::string_view>& arguments) { return app.run(arguments); }
};

// ---- Help and parse errors through run() ----

void test_help_returns_zero_without_loading()
{
    for (const std::vector<std::string_view>& arguments :
         {std::vector<std::string_view>{"--help"}, std::vector<std::string_view>{"analyze", "--help"}}) {
        Harness h;
        expect(h.run(arguments) == 0, "T1e: help returns 0");
        expect(contains(h.out.str(), "Usage"), "T1e: help prints usage to out");
        expect(h.source.factory_calls == 0 && h.source.load_calls == 0, "T1e: help never builds or loads a source");
        expect(h.exported.save_calls == 0, "T1e: help never saves");
    }
}

void test_parse_error_returns_one_without_loading()
{
    Harness h;
    expect(h.run({"analyze", "--bogus"}) == 1, "T2: parse error returns 1");
    expect(contains(h.err.str(), "--bogus"), "T2: parse error message goes to err");
    expect(h.source.factory_calls == 0 && h.source.load_calls == 0, "T2: parse error never loads");
    expect(h.exported.save_calls == 0, "T2: parse error never saves");
}

void test_two_queries_returns_one()
{
    Harness h;
    expect(h.run({"stars:>1000", "language:C++"}) == 1, "T2g: two queries returns 1 through run()");
    expect(h.source.load_calls == 0, "T2g: nothing is loaded");
}

// ---- T3 / T4: collection workflow ----

void test_collection_prints_and_saves_same_vector()
{
    Harness h;
    const auto s = sample_set();
    h.source.repositories = {s[5], s[0], s[2]};  // zeta, alpha, gamma: deliberately not sorted

    expect(h.run({}) == 0, "T3: collection returns 0");
    expect(h.source.load_calls == 1, "T3: source loaded exactly once");
    expect(h.source.last_command && std::holds_alternative<CollectionOptions>(h.source.last_command->options),
        "T3: factory was asked for a collection source");
    expect_in_order(h.out.str(), {"zeta/python", "alpha/cpp-a", "gamma/cpp-below"},
        "T3: rows printed in source order");
    expect(h.exported.save_calls == 1, "T3: saved exactly once");
    expect_names(h.exported.repositories, {"zeta/python", "alpha/cpp-a", "gamma/cpp-below"},
        "T3: exporter received the same repositories in the same order");
    expect(h.exported.path == "repositories.json", "T3: collection saves to repositories.json");
}

void test_collection_passes_query_to_factory()
{
    Harness h;
    h.run({"language:C++ stars:>500"});
    const CollectionOptions* options = h.source.last_command
        ? std::get_if<CollectionOptions>(&h.source.last_command->options)
        : nullptr;
    expect(options != nullptr && options->query == "language:C++ stars:>500",
        "factory receives the parsed collection query");
}

void test_collection_load_failures()
{
    for (const std::string message :
         {"GitHub request failed: connection refused", "GitHub API returned 401: Bad credentials"}) {
        Harness h;
        h.source.error = message;
        expect(h.run({}) == 1, "T4: failed load returns 1");
        expect(contains(h.err.str(), message), "T4: err contains the source's message: " + message);
        expect(h.exported.save_calls == 0, "T4: failed load never saves");
        expect(!contains(h.out.str(), "Exported") && !contains(h.out.str(), "Saved"),
            "T4: no success message after a failed load");
    }
}

void test_collection_export_failure()
{
    Harness h;
    h.source.repositories = sample_set();
    h.exported.error = "cannot write repositories.json: permission denied";
    expect(h.run({}) == 1, "collection export failure returns 1");
    expect(contains(h.err.str(), "repositories.json"), "collection export failure names the path");
}

// ---- T8 through run(): analysis load failure ----

void test_analysis_load_failure_skips_everything()
{
    Harness h;
    h.source.error = "missing.json: file not found";
    expect(h.run({"analyze", "--input", "missing.json"}) == 1, "T8: failed load returns 1");
    expect(contains(h.err.str(), "missing.json"), "T8: err names the path");
    expect(!contains(h.out.str(), "Repositories Selected"), "T8: no summary after a failed load");
    expect(h.exported.save_calls == 0, "T8: failed load never saves");
}

void test_analysis_passes_options_to_factory()
{
    Harness h;
    h.source.repositories = sample_set();
    h.run({"analyze", "--input", "data.json"});
    const AnalysisOptions* options = h.source.last_command
        ? std::get_if<AnalysisOptions>(&h.source.last_command->options)
        : nullptr;
    expect(options != nullptr && options->input_path == "data.json",
        "factory receives the parsed analysis options");
}

// ---- T12: one selection, two outputs ----

void test_analysis_prints_and_exports_same_selection()
{
    Harness h;
    h.source.repositories = sample_set();
    const std::vector<std::string> expected{"delta/rust", "alpha/cpp-a", "beta/cpp-b"};

    expect(h.run({"analyze", "--min-stars", "5000", "--top", "3", "--output", "out.json"}) == 0,
        "T12: analysis returns 0");

    const std::string out = h.out.str();
    expect(contains(out, "Repositories loaded: 6"), "T12: summary shows loaded count");
    expect(contains(out, "Repositories Selected: 3"), "T12: summary shows selected count");
    expect_in_order(out, {"Repositories Selected: 3", "delta/rust", "alpha/cpp-a", "beta/cpp-b",
                          "Exported 3 repositories to out.json"},
        "T12: summary, then rows in selected order, then the success message last");
    expect(!contains(out, "epsilon/no-lang"), "T12: the 4th match is not printed");

    expect(h.exported.save_calls == 1, "T12: saved exactly once");
    expect_names(h.exported.repositories, expected, "T12: exporter received the printed selection");
    expect(h.exported.path == "out.json", "T12: saved to --output path");
}

void test_analysis_selects_strategy_from_sort_key()
{
    {
        Harness h;
        h.source.repositories = sample_set();
        h.run({"analyze", "--sort", "forks", "--top", "2"});
        expect_names(h.exported.repositories, {"zeta/python", "beta/cpp-b"}, "--sort forks uses ForksSortStrategy");
    }
    {
        Harness h;
        h.source.repositories = sample_set();
        h.run({"analyze", "--sort", "updated", "--top", "2"});
        expect_names(h.exported.repositories, {"epsilon/no-lang", "gamma/cpp-below"},
            "--sort updated uses UpdatedSortStrategy");
    }
    {
        Harness h;
        h.source.repositories = sample_set();
        h.run({"analyze", "--top", "2"});
        expect_names(h.exported.repositories, {"delta/rust", "alpha/cpp-a"}, "default sort is stars");
    }
}

// ---- T13: empty selection ----

void test_analysis_empty_selection_still_succeeds()
{
    Harness h;
    h.source.repositories = sample_set();
    expect(h.run({"analyze", "--min-stars", "1000000"}) == 0, "T13: empty selection returns 0");
    expect(contains(h.out.str(), "Repositories Selected: 0"), "T13: summary reports 0 selected");
    expect(h.exported.save_calls == 1 && h.exported.repositories.empty(),
        "T13: exporter is still called, with an empty vector");
    expect(contains(h.out.str(), "Exported 0 repositories"), "T13: success message reports 0");
}

// ---- T14(a): export failure ----

void test_analysis_export_failure()
{
    Harness h;
    h.source.repositories = sample_set();
    h.exported.error = "cannot write out.json: permission denied";
    expect(h.run({"analyze", "--output", "out.json"}) == 1, "T14a: export failure returns 1");
    expect(contains(h.err.str(), "out.json"), "T14a: err names the output path");
    expect(!contains(h.out.str(), "Exported"), "T14a: no success message after a failed export");
}

} // namespace

int main()
{
    run_test("test_help_returns_zero_without_loading", test_help_returns_zero_without_loading);
    run_test("test_parse_error_returns_one_without_loading", test_parse_error_returns_one_without_loading);
    run_test("test_two_queries_returns_one", test_two_queries_returns_one);
    run_test("test_collection_prints_and_saves_same_vector", test_collection_prints_and_saves_same_vector);
    run_test("test_collection_passes_query_to_factory", test_collection_passes_query_to_factory);
    run_test("test_collection_load_failures", test_collection_load_failures);
    run_test("test_collection_export_failure", test_collection_export_failure);
    run_test("test_analysis_load_failure_skips_everything", test_analysis_load_failure_skips_everything);
    run_test("test_analysis_passes_options_to_factory", test_analysis_passes_options_to_factory);
    run_test("test_analysis_prints_and_exports_same_selection", test_analysis_prints_and_exports_same_selection);
    run_test("test_analysis_selects_strategy_from_sort_key", test_analysis_selects_strategy_from_sort_key);
    run_test("test_analysis_empty_selection_still_succeeds", test_analysis_empty_selection_still_succeeds);
    run_test("test_analysis_export_failure", test_analysis_export_failure);
    return finish("crawler application");
}
