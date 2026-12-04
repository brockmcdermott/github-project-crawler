#include "command_line_parser.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>

namespace {
//-----------------------------------------------------------------------------
// Purpose: Returns true if a given argument index exists and is not a flag and correct type
// to validate arguments before putting them into fields
//-----------------------------------------------------------------------------
enum Type { INT, STR, KEY, FIL };
bool validate(const std::vector<std::string_view>& arguments, size_t index, Type type)
{
    std::size_t size = arguments.size();
    if (index >= size)
        return false;
    std::string argument(arguments.at(index));

    if (argument == "--input" || argument == "--output" || argument == "--min-stars"
        || argument == "--language" || argument == "--sort" || argument == "--top"
        || argument == "-h" || argument == "--help")
        return false;
    // has to match a specific command to return false otherwise if you for some reason named a file
    // --something.json a more elegant detector would reject it even if its valid.

    switch (type) {
    case INT:
        if (argument.empty() || !std::all_of(argument.begin(), argument.end(), [](unsigned char c) {
                return std::isdigit(c);
            }))
            return false;
        break;
    case KEY: // already a valid string but needs to be one of these specific ones
        if (!(argument == "stars" || argument == "forks" || argument == "updated"))
            throw std::invalid_argument(argument + " is not a valid sorting key for --sort");
        break;
    // STR is always type-wise correct as input is a string so no case
    case STR:
        break;
    // Just make sure the file is not empty
    case FIL:
        if (argument == "")
            return false;
        break;
    }

    return true;
}
inline void noarg(std::string command)
{
    throw std::invalid_argument("expected argument after " + command);
}
inline void usedarg(std::string command)
{
    throw std::invalid_argument("parameter repeated " + command);
}
}

//-----------------------------------------------------------------------------
// Purpose: Takes arbitrary CLI input, parses it either as an analysis or
// collections and places either analysisOptions or collectionOptions into
// returned ParsedCommand in a struct
// thows errors on invalid input
// outputs: ParsedCommand{options}
//-----------------------------------------------------------------------------
ParsedCommand CommandLineParser::parse(const std::vector<std::string_view>& arguments) const
{
    if (arguments.empty())
        return {};
    ParsedCommand result;
    if (arguments.front() == "analyze") {
        enum Args { INPUT, OUTPUT, MINSTAR, LANGUAGE, SORT, TOP, COUNT };
        bool used[COUNT] {}; // array to keep track of which arguments have been used before
                             // simplest solution I could think of.
        AnalysisOptions options;
        for (size_t i = 1; i < arguments.size(); i += 2) {
            std::string_view argument = arguments.at(i);
            // the amount of args too small for me to bother abstracting this as a template 
            // function
            if (argument == "--input") {
                if (validate(arguments, i + 1, FIL)) {
                    if (used[INPUT])
                        usedarg("--input");
                    options.input_path = arguments.at(i + 1);
                    used[INPUT] = true;
                } else
                    noarg("--input");
            }

            else if (argument == "--output") {
                if (validate(arguments, i + 1, FIL)) {
                    if (used[OUTPUT])
                        usedarg("--output");
                    options.output_path = arguments.at(i + 1);
                    used[OUTPUT] = true;
                } else
                    noarg("--output");
            }

            else if (argument == "--min-stars") {
                if (validate(arguments, i + 1, INT)) {
                    if (used[MINSTAR])
                        usedarg("--min-stars");
                    options.min_stars = std::stoull(std::string(arguments.at(i + 1)));
                    used[MINSTAR] = true;
                } else
                    noarg("--min-stars");
            }

            else if (argument == "--language") {
                if (validate(arguments, i + 1, STR)) {
                    if (used[LANGUAGE])
                        usedarg("--language");
                    options.language = arguments.at(i + 1);
                    used[LANGUAGE] = true;
                } else
                    noarg("--language");
            }

            else if (argument == "--sort") {
                if (validate(arguments, i + 1, KEY)) {
                    if (used[SORT])
                        usedarg("--sort");
                    options.sort_key = arguments.at(i + 1);
                    used[SORT] = true;
                } else
                    noarg("--sort");
            }

            else if (argument == "--top") {
                if (validate(arguments, i + 1, INT)) {
                    if (used[TOP])
                        usedarg("--top");
                    options.top_n = std::stoull(std::string(arguments.at(i + 1)));
                    if (options.top_n < 1)
                        throw std::invalid_argument("--top: top_n must be a natural number");
                    used[TOP] = true;
                } else
                    noarg("--top");
            }

            else if (argument == "--help" || argument == "-h") {
                result.show_help = true;
                return result;
            }

            else
                throw std::invalid_argument(std::string(argument) + " is not a valid argument");
        }
        result = ParsedCommand { options };
    }

    else {

        std::string_view argument = arguments.front();
        if (argument == "-h" || argument == "--help") {
            result.show_help = true;
            return result;
        }
        if (argument.empty())
            throw std::invalid_argument("search query cannot be empty");
        if (arguments.size() > 1)
            throw std::invalid_argument(
                "expected at most one search query; wrap queries containing spaces in quotes");
        CollectionOptions options;
        options.query = argument;
        result = ParsedCommand { options };
    }

    return result;
}

//-----------------------------------------------------------------------------
// Purpose: Returns usage string
//-----------------------------------------------------------------------------
namespace {
constexpr std::string_view program_name { "github_project_crawler" };
} // never given argv[0] so just going to make it a constant as if its a real cli tool that name
  // should be known at compile time anyways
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
