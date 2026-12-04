#include "repository_analyzer_v2.h"
#include <algorithm>
#include <stdexcept>

//-----------------------------------------------------------------------------
// Purpose: Predicate for the filtering done in analyze, it returns 
// if the repo is above minimum amount of stars and, if it matches the language
// if the language exists in options
//-----------------------------------------------------------------------------
namespace{
    inline bool matches_filters(const Repository& repository, const AnalysisOptions& options)
    {
        return (repository.stars>=options.min_stars)&&(options.language.empty()||(repository.language==options.language));
    }
}

//-----------------------------------------------------------------------------
// Purpose: filters, then sorts, then keeps top N of the repo list and returns 
// the modified list
//-----------------------------------------------------------------------------
std::vector<Repository> RepositoryAnalyzer::analyze(const std::vector<Repository>& repositories, const AnalysisOptions& options, const SortStrategy& sort_strategy) const
{
  std::vector<Repository> result;
  //filter
  std::copy_if (repositories.begin(), repositories.end(), std::back_inserter(result), [&options](const Repository& a){
        return matches_filters(a, options);
  });
  //sort
  sort_strategy.sort(result);
  //head
  if(result.size()>options.top_n) result.resize(options.top_n);
  
  return result;
}


