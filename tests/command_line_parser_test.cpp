// T1 (R1) normal parsing and T2 (R1, R8, R10) parse errors for CommandLineParser.
// See design.md §3. The run()-level parts of T1(e) and T2 are in
// crawler_application_test.cpp.

#include "command_line_parser.h"
#include "test_support.h"

#include <stdexcept>
#include <string_view>
#include <variant>
#include <vector>

using namespace test_support;

namespace {

ParsedCommand parse(const std::vector<std::string_view>& arguments)
{
    return CommandLineParser{}.parse(arguments);
}

// ---- T1: normal cases ----

void test_no_arguments_is_default_collection()
{
    const ParsedCommand command = parse({});
    expect(!command.show_help, "T1a: show_help is false");
    expect(std::holds_alternative<CollectionOptions>(command.options), "T1a: no arguments means collection mode");
    if (const auto* options = std::get_if<CollectionOptions>(&command.options)) {
        expect(options->query == "stars:>1000", "T1a: default query is stars:>1000");
        expect(options->count == 100, "T1a: default count is 100");
    }
}

void test_one_query_argument()
{
    const ParsedCommand command = parse({"language:C++ stars:>500"});
    expect(std::holds_alternative<CollectionOptions>(command.options), "T1b: a query means collection mode");
    if (const auto* options = std::get_if<CollectionOptions>(&command.options)) {
        expect(options->query == "language:C++ stars:>500", "T1b: query is stored as given");
        expect(options->count == 100, "T1b: count keeps its default");
    }
}

void test_analyze_alone_uses_defaults()
{
    const ParsedCommand command = parse({"analyze"});
    expect(std::holds_alternative<AnalysisOptions>(command.options), "T1c: \"analyze\" means analysis mode");
    if (const auto* options = std::get_if<AnalysisOptions>(&command.options)) {
        expect(options->input_path == "repositories.json", "T1c: default input is repositories.json");
        expect(options->min_stars == 0, "T1c: default min stars is 0");
        expect(options->language.empty(), "T1c: default language is empty (any)");
        expect(options->sort_key == "stars", "T1c: default sort is stars");
        expect(options->top_n == 10, "T1c: default top N is 10");
        expect(options->output_path == "selected.json", "T1c: default output is selected.json");
    }
}

void test_analyze_with_every_option()
{
    const ParsedCommand command = parse({
        "analyze", "--input", "data.json", "--min-stars", "5000", "--language", "C++",
        "--sort", "forks", "--top", "5", "--output", "out.json"});
    expect(std::holds_alternative<AnalysisOptions>(command.options), "T1d: analysis mode");
    if (const auto* options = std::get_if<AnalysisOptions>(&command.options)) {
        expect(options->input_path == "data.json", "T1d: --input");
        expect(options->min_stars == 5000, "T1d: --min-stars");
        expect(options->language == "C++", "T1d: --language");
        expect(options->sort_key == "forks", "T1d: --sort");
        expect(options->top_n == 5, "T1d: --top");
        expect(options->output_path == "out.json", "T1d: --output");
    }
}

void test_options_in_any_order()
{
    const ParsedCommand command = parse({"analyze", "--top", "3", "--sort", "updated"});
    if (const auto* options = std::get_if<AnalysisOptions>(&command.options)) {
        expect(options->top_n == 3 && options->sort_key == "updated",
            "analysis options can appear in any order");
    } else {
        expect(false, "analysis options in any order still mean analysis mode");
    }
}

void test_help_flags()
{
    expect(parse({"--help"}).show_help, "T1e: --help sets show_help");
    expect(parse({"-h"}).show_help, "T1e: -h sets show_help");
    expect(parse({"analyze", "--help"}).show_help, "T1e: analyze --help sets show_help");
}

void test_similar_word_is_a_query_not_a_mode()
{
    const ParsedCommand command = parse({"analyse"});
    expect(std::holds_alternative<CollectionOptions>(command.options),
        "T2: \"analyse\" is a collection query, not analysis mode");
    if (const auto* options = std::get_if<CollectionOptions>(&command.options)) {
        expect(options->query == "analyse", "T2: \"analyse\" is stored as the query");
    }
}

void test_usage_mentions_both_modes()
{
    const std::string text = CommandLineParser{}.usage();
    expect(contains(text, "Usage"), "usage text starts with Usage");
    expect(contains(text, "analyze"), "usage text mentions analyze mode");
    expect(contains(text, "--min-stars"), "usage text lists analysis options");
}

// ---- T2: errors ----

void test_unknown_option()
{
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--bogus"}); },
        "--bogus", "T2a: unknown analysis option is rejected and named");
}

void test_missing_value()
{
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--top"}); },
        "--top", "T2b: --top with no value is rejected");
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--input", "--top", "3"}); },
        "--input", "T2b: an option followed by another option has no value");
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--language", "--bogus"}); },
        "--language", "T2b: an unknown flag is not consumed as an option value");
}

void test_bad_min_stars()
{
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--min-stars", "abc"}); },
        "--min-stars", "T2c: --min-stars abc is rejected");
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--min-stars", "-1"}); },
        "--min-stars", "T2c: --min-stars -1 is rejected");
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--min-stars", "12x"}); },
        "--min-stars", "T2c: --min-stars with trailing junk is rejected");
    expect_throws<std::invalid_argument>(
        [] { parse({"analyze", "--min-stars", "999999999999999999999999999999"}); },
        "--min-stars", "T2c: --min-stars overflow is rejected with a named error");
}

void test_top_zero()
{
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--top", "0"}); },
        "--top", "T2d: --top 0 is rejected");
}

void test_unsupported_sort_key()
{
    expect_throws<std::invalid_argument>([] { parse({"analyze", "--sort", "name"}); },
        "--sort", "T2e: --sort name is rejected");
}

void test_repeated_option()
{
    expect_throws<std::invalid_argument>(
        [] { parse({"analyze", "--language", "C++", "--language", "Rust"}); },
        "--language", "T2f: a repeated analysis option is rejected");
}

void test_two_collection_queries()
{
    expect_throws<std::invalid_argument>([] { parse({"stars:>1000", "language:C++"}); },
        "query", "T2g: two separate query arguments are rejected");
}

} // namespace

int main()
{
    run_test("test_no_arguments_is_default_collection", test_no_arguments_is_default_collection);
    run_test("test_one_query_argument", test_one_query_argument);
    run_test("test_analyze_alone_uses_defaults", test_analyze_alone_uses_defaults);
    run_test("test_analyze_with_every_option", test_analyze_with_every_option);
    run_test("test_options_in_any_order", test_options_in_any_order);
    run_test("test_help_flags", test_help_flags);
    run_test("test_similar_word_is_a_query_not_a_mode", test_similar_word_is_a_query_not_a_mode);
    run_test("test_usage_mentions_both_modes", test_usage_mentions_both_modes);
    run_test("test_unknown_option", test_unknown_option);
    run_test("test_missing_value", test_missing_value);
    run_test("test_bad_min_stars", test_bad_min_stars);
    run_test("test_top_zero", test_top_zero);
    run_test("test_unsupported_sort_key", test_unsupported_sort_key);
    run_test("test_repeated_option", test_repeated_option);
    run_test("test_two_collection_queries", test_two_collection_queries);
    return finish("command line parser");
}
