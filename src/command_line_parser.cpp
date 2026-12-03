#include "command_line_parser.h"

#include <stdexcept>

// Reuse ideas from search_options.cpp and analysis_options.cpp (option_value,
// parse_unsigned, parse_top_n, is_supported_sort_key) but don't edit or delete
// those files; they go away at Integration.

ParsedCommand CommandLineParser::parse(const std::vector<std::string_view>& arguments) const
{
    // TODO (D1)
    (void)arguments;
    throw std::logic_error("not implemented: CommandLineParser::parse");
}

std::string CommandLineParser::usage() const
{
    // TODO (D1)
    throw std::logic_error("not implemented: CommandLineParser::usage");
}
