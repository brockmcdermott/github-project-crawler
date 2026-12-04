#pragma once

// CommandLineParser (design.md §2.3, §2.7). Replaces parse_command_line and
// parse_analysis_command_line with one class.

#include <string>
#include <string_view>
#include <vector>

#include "parsed_command.h"

class CommandLineParser {
public:
    // arguments excludes the program name (argv[0]).
    //
    // First argument "analyze" -> AnalysisOptions; anything else -> CollectionOptions
    // with zero or one query. Omitted fields keep the defaults from
    // collection_options.h / analysis_options.h. "-h" or "--help" sets show_help.
    //
    // Throws std::invalid_argument, naming the offending option, value or
    // argument count, for: unknown options, a missing value, a non-numeric or
    // negative --min-stars, --top 0, an unsupported --sort key, a repeated
    // analysis option, or more than one collection query.
    ParsedCommand parse(const std::vector<std::string_view>& arguments) const;

    // Help text printed by CrawlerApplication for -h/--help. Should mention both
    // modes (collection and "analyze") and the analysis options.
    // (Not in design.md's declarations; run() needs it to print usage.)
    std::string usage() const;
};
