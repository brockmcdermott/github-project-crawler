#include "sort_strategy.h"

#include <algorithm>
#include <functional>

namespace {

template <typename PrimaryValue>
void sort_descending(
    std::vector<Repository>& repositories,
    PrimaryValue primary_value)
{
    std::sort(
        repositories.begin(),
        repositories.end(),
        [primary_value](const Repository& left, const Repository& right) {
            const auto& left_value = std::invoke(primary_value, left);
            const auto& right_value = std::invoke(primary_value, right);
            if (left_value != right_value) {
                return left_value > right_value;
            }
            if (left.owner != right.owner) {
                return left.owner < right.owner;
            }
            return left.name < right.name;
        });
}

} // namespace

void StarsSortStrategy::sort(std::vector<Repository>& repositories) const
{
    sort_descending(repositories, &Repository::stars);
}

void ForksSortStrategy::sort(std::vector<Repository>& repositories) const
{
    sort_descending(repositories, &Repository::forks);
}

void UpdatedSortStrategy::sort(std::vector<Repository>& repositories) const
{
    sort_descending(repositories, &Repository::updated_at);
}
