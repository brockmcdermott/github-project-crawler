#include "sort_strategy.h"

#include <algorithm>

namespace {
//-----------------------------------------------------------------------------
// Purpose: By using stable sort can make it tie break by name and owner 
// without additional logic on my behalf.
//-----------------------------------------------------------------------------
void StableSortByNameAndOwner(std::vector<Repository>& repositories)
{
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
