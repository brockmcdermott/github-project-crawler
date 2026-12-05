#include "repository_analyzer.h"

#include <algorithm>
#include <iterator>

namespace {

bool matches_filters(
    const Repository& repository,
    const AnalysisOptions& options)
{
    return repository.stars >= options.min_stars
        && (options.language.empty() || repository.language == options.language);
}

} // namespace

std::vector<Repository> RepositoryAnalyzer::analyze(
    const std::vector<Repository>& repositories,
    const AnalysisOptions& options,
    const SortStrategy& sort_strategy) const
{
    std::vector<Repository> selected;
    selected.reserve(repositories.size());
    std::copy_if(
        repositories.begin(),
        repositories.end(),
        std::back_inserter(selected),
        [&options](const Repository& repository) {
            return matches_filters(repository, options);
        });

    sort_strategy.sort(selected);
    if (selected.size() > options.top_n) {
        selected.resize(options.top_n);
    }
    return selected;
}
