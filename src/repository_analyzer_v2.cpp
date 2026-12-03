#include "repository_analyzer_v2.h"

#include <stdexcept>

std::vector<Repository> RepositoryAnalyzer::analyze(
    const std::vector<Repository>& repositories,
    const AnalysisOptions& options,
    const SortStrategy& sort_strategy) const
{
    // TODO (C2)
    (void)repositories;
    (void)options;
    (void)sort_strategy;
    throw std::logic_error("not implemented: RepositoryAnalyzer::analyze");
}

bool RepositoryAnalyzer::matches_filters(
    const Repository& repository,
    const AnalysisOptions& options) const
{
    // TODO (C2)
    (void)repository;
    (void)options;
    throw std::logic_error("not implemented: RepositoryAnalyzer::matches_filters");
}
