#include "command_line_parser.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace {

enum class AnalysisOption : std::size_t {
    input,
    output,
    min_stars,
    language,
    sort,
    top,
    count,
};

using SeenOptions =
    std::array<bool, static_cast<std::size_t>(AnalysisOption::count)>;

void mark_once(
    SeenOptions& seen,
    AnalysisOption option,
    std::string_view option_name)
{
    bool& was_seen = seen.at(static_cast<std::size_t>(option));
    if (was_seen) {
        throw std::invalid_argument(
            "analysis option repeated: " + std::string(option_name));
    }
    was_seen = true;
}

std::string_view require_value(
    const std::vector<std::string_view>& arguments,
    std::size_t& index,
    std::string_view option_name)
{
    if (index + 1 >= arguments.size()) {
        throw std::invalid_argument(
            "missing value for " + std::string(option_name));
    }

    const std::string_view value = arguments[++index];
    if (value.empty() || value == "-h" || value.starts_with("--")) {
        throw std::invalid_argument(
            "missing value for " + std::string(option_name));
    }
    return value;
}

std::uint64_t parse_unsigned(
    std::string_view value,
    std::string_view option_name)
{
    std::uint64_t parsed{};
    const char* const begin = value.data();
    const char* const end = begin + value.size();
    const auto result = std::from_chars(begin, end, parsed);

    if (value.empty() || result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument(
            std::string(option_name) + " must be a non-negative whole number");
    }
    return parsed;
}

std::size_t parse_top(std::string_view value)
{
    const std::uint64_t parsed = parse_unsigned(value, "--top");
    if (parsed == 0) {
        throw std::invalid_argument("--top must be greater than zero");
    }
    if (parsed > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument("--top is too large for this system");
    }
    return static_cast<std::size_t>(parsed);
}

bool is_sort_key(std::string_view value)
{
    return value == "stars" || value == "forks" || value == "updated";
}

constexpr std::string_view program_name{"github_project_crawler"};

} // namespace

ParsedCommand CommandLineParser::parse(
    const std::vector<std::string_view>& arguments) const
{
    if (arguments.empty()) {
        return ParsedCommand{CollectionOptions{}, false};
    }

    if (arguments.front() != "analyze") {
        if (arguments.front() == "-h" || arguments.front() == "--help") {
            return ParsedCommand{CollectionOptions{}, true};
        }
        if (arguments.front().empty()) {
            throw std::invalid_argument("search query cannot be empty");
        }
        if (arguments.size() > 1) {
            throw std::invalid_argument(
                "expected at most one search query; wrap queries containing spaces in quotes");
        }

        CollectionOptions options;
        options.query = arguments.front();
        return ParsedCommand{std::move(options), false};
    }

    AnalysisOptions options;
    SeenOptions seen{};

    for (std::size_t index = 1; index < arguments.size(); ++index) {
        const std::string_view argument = arguments[index];

        if (argument == "-h" || argument == "--help") {
            return ParsedCommand{std::move(options), true};
        }
        if (argument == "--input") {
            mark_once(seen, AnalysisOption::input, argument);
            options.input_path = require_value(arguments, index, argument);
        } else if (argument == "--output") {
            mark_once(seen, AnalysisOption::output, argument);
            options.output_path = require_value(arguments, index, argument);
        } else if (argument == "--min-stars") {
            mark_once(seen, AnalysisOption::min_stars, argument);
            options.min_stars = parse_unsigned(
                require_value(arguments, index, argument), argument);
        } else if (argument == "--language") {
            mark_once(seen, AnalysisOption::language, argument);
            options.language = require_value(arguments, index, argument);
        } else if (argument == "--sort") {
            mark_once(seen, AnalysisOption::sort, argument);
            const std::string_view value =
                require_value(arguments, index, argument);
            if (!is_sort_key(value)) {
                throw std::invalid_argument(
                    "--sort must be one of: stars, forks, updated");
            }
            options.sort_key = value;
        } else if (argument == "--top") {
            mark_once(seen, AnalysisOption::top, argument);
            options.top_n = parse_top(
                require_value(arguments, index, argument));
        } else {
            throw std::invalid_argument(
                "unknown analysis option: " + std::string(argument));
        }
    }

    return ParsedCommand{std::move(options), false};
}

std::string CommandLineParser::usage() const
{
    const std::string name(program_name);
    return "Usage:\n"
           "  "
        + name
        + " [SEARCH_QUERY]\n"
          "  "
        + name
        + " analyze [OPTIONS]\n"
          "\n"
          "Collection mode (default):\n"
          "  Collect 100 public repositories matching a GitHub search query and save\n"
          "  them to repositories.json. The default query is stars:>1000.\n"
          "  Quote queries that contain spaces. Set GITHUB_TOKEN for a higher rate limit.\n"
          "\n"
          "Analysis mode:\n"
          "  Load a local dataset, filter, sort, and keep the top N, then print the\n"
          "  selection and export it as JSON.\n"
          "\n"
          "Analysis options:\n"
          "  --input PATH       Dataset path (default: repositories.json)\n"
          "  --min-stars N      Keep repositories with at least N stars (default: 0)\n"
          "  --language NAME    Keep only repositories whose language is exactly NAME\n"
          "  --sort KEY         Sort by stars, forks, or updated (default: stars)\n"
          "  --top N            Select at most N repositories, N > 0 (default: 10)\n"
          "  --output PATH      Export path (default: selected.json)\n"
          "\n"
          "  -h, --help         Show this help message\n"
          "\n"
          "Examples:\n"
          "  "
        + name
        + "\n"
          "  "
        + name
        + " 'language:C++ stars:>500'\n"
          "  "
        + name + " analyze --min-stars 5000 --language C++ --sort forks --top 5\n";
}
