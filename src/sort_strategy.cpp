#include "sort_strategy.h"

#include <algorithm>

namespace {
//-----------------------------------------------------------------------------
// Purpose: Orders repo list S.T when stable sorted again it naturally 
// tie breaks by Name then Owner asc
//-----------------------------------------------------------------------------
void StableSortByNameAndOwner(std::vector<Repository>& repositories)
{
    //Sort by least significant key first
    std::stable_sort(repositories.begin(), repositories.end(), [](const Repository& a, const Repository& b)
    {
        return a.name<b.name;
    });
    std::stable_sort(repositories.begin(), repositories.end(), [](const Repository& a, const Repository& b)
    {
        return a.owner<b.owner;
    });
    //who cares if its sorting everything 3 times with lists of repositories this small it does not really matter
}

} 
//-----------------------------------------------------------------------------
// Purpose: Sorts by respective criteria decending passed by reference and 
// directly mutates repository list
//-----------------------------------------------------------------------------
void StarsSortStrategy::sort(std::vector<Repository>& repositories) const
{
    StableSortByNameAndOwner(repositories);
    std::stable_sort(repositories.begin(), repositories.end(), [](const Repository& a, const Repository& b)
    {
        return a.stars>b.stars;
    });
}

void ForksSortStrategy::sort(std::vector<Repository>& repositories) const
{
    StableSortByNameAndOwner(repositories);
    std::stable_sort(repositories.begin(), repositories.end(), [](const Repository& a, const Repository& b)
    {
        return a.forks>b.forks;
    });
}

void UpdatedSortStrategy::sort(std::vector<Repository>& repositories) const
{
    StableSortByNameAndOwner(repositories);
    std::stable_sort(repositories.begin(), repositories.end(), [](const Repository& a, const Repository& b)
    {
        return a.updated_at>b.updated_at;
    });
}
