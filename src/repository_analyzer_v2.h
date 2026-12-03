#pragma once

// RepositoryAnalyzer (design.md §2.4). Named _v2 until Integration so the old
// repository_analyzer.h keeps building; rename it then.

#include <vector>

#include "analysis_options.h"
#include "repository.h"
#include "sort_strategy.h"

class RepositoryAnalyzer {
public:
    // Filter -> Sort -> Top N. Returns a new vector; never modifies the input.
    //   Filter: stars >= options.min_stars, and language == options.language
    //           when options.language is non-empty (exact, case-sensitive).
    //   Sort:   delegate to sort_strategy.
    //   Top N:  keep the first options.top_n (all of them if fewer remain).
    std::vector<Repository> analyze(
        const std::vector<Repository>& repositories,
        const AnalysisOptions& options,
        const SortStrategy& sort_strategy) const;

private:
    bool matches_filters(
        const Repository& repository,
        const AnalysisOptions& options) const;
};
