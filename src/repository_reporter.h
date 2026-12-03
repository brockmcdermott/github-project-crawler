#pragma once

// RepositoryReporter (design.md §2.7). Replaces the Reporter:: namespace and
// RepositoryStore::print. Keep the output format from reporter.cpp / README.

#include <cstddef>
#include <ostream>
#include <vector>

#include "analysis_options.h"
#include "repository.h"

class RepositoryReporter {
public:
    explicit RepositoryReporter(std::ostream& out);

    // Dataset path, loaded count, min stars, language ("any" when empty),
    // sort key, top N, output path, selected count.
    void print_summary(
        const AnalysisOptions& options,
        std::size_t loaded_count,
        std::size_t selected_count) const;

    // One numbered line per repository, in vector order. Empty language
    // prints as "(none)". Prints nothing for an empty vector.
    void print_rows(const std::vector<Repository>& repositories) const;

private:
    std::ostream& out_;
};
