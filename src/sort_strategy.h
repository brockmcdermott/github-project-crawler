#pragma once

#include <vector>

#include "repository.h"

// Strategy pattern for R7 (design.md §2.4 and "Optional Bonus: Strategy Pattern").
//
// Every concrete strategy sorts in DESCENDING order of its primary field.
// When the primary field ties, break the tie by owner ascending, then name ascending.
// The strategies hold no data members; RepositoryAnalyzer calls sort() on its
// internal (already filtered) copy, which is why the vector is a non-const reference.

class SortStrategy {
public:
    virtual void sort(std::vector<Repository>& repositories) const = 0;
    virtual ~SortStrategy() = default;
};

class StarsSortStrategy final : public SortStrategy {
public:
    void sort(std::vector<Repository>& repositories) const override;
};

class ForksSortStrategy final : public SortStrategy {
public:
    void sort(std::vector<Repository>& repositories) const override;
};

// updated_at is an ISO 8601 string, so comparing the strings directly
// gives chronological order (design.md §2.4).
class UpdatedSortStrategy final : public SortStrategy {
public:
    void sort(std::vector<Repository>& repositories) const override;
};
