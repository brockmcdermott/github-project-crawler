#pragma once

#include "analysis_options.h"
#include "collection_options.h"

#include <variant>

struct ParsedCommand {
    std::variant<CollectionOptions, AnalysisOptions> options;
    bool show_help{};
};
