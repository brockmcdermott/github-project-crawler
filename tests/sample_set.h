#pragma once

// Shared test data for the C1, C2 and D3 tests.

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "repository.h"

inline Repository make_repository(
    std::string owner,
    std::string name,
    std::uint64_t stars,
    std::uint64_t forks,
    std::string language,
    std::string updated_at)
{
    Repository repository;
    repository.owner = owner;
    repository.name = name;
    repository.description = "";
    repository.stars = stars;
    repository.forks = forks;
    repository.language = std::move(language);
    repository.size = 0;
    repository.updated_at = std::move(updated_at);
    repository.url = "https://github.com/" + owner + "/" + name;
    return repository;
}

// "Sample set S" from design.md §3:
//   - alpha and beta: 5000 stars, C++ (tie broken by owner)
//   - gamma: 4999 stars, C++ (one below the 5000 threshold)
//   - delta: 8000 stars, Rust
//   - epsilon: 5000 stars, empty language
//   - alpha and delta share forks (300); gamma and epsilon share updated_at
//   - zeta: an unrelated Python repository so filters have something to drop
//
// Expected full orders:
//   stars:   delta, alpha, beta, epsilon, gamma, zeta
//   forks:   zeta, beta, alpha, delta, epsilon, gamma
//   updated: epsilon, gamma, alpha, beta, delta, zeta
inline std::vector<Repository> sample_set()
{
    return {
        make_repository("alpha",   "cpp-a",     5000, 300, "C++",    "2026-10-10T08:30:00Z"),
        make_repository("beta",    "cpp-b",     5000, 800, "C++",    "2026-10-01T12:00:00Z"),
        make_repository("gamma",   "cpp-below", 4999, 50,  "C++",    "2026-10-18T03:10:00Z"),
        make_repository("delta",   "rust",      8000, 300, "Rust",   "2026-09-15T20:45:00Z"),
        make_repository("epsilon", "no-lang",   5000, 120, "",       "2026-10-18T03:10:00Z"),
        make_repository("zeta",    "python",    2500, 900, "Python", "2026-08-20T16:00:00Z"),
    };
}

// Owners in S are all different, so S never exercises the name tie-break.
// This set does:
//   - alpha/zeta vs beta/aaa tie on stars: owner wins (alpha first) even
//     though "aaa" < "zeta" by name.
//   - alpha/mid vs alpha/zeta tie on stars with the same owner: name decides.
// Expected by stars: gamma/x, alpha/mid, alpha/zeta, beta/aaa, delta/y
inline std::vector<Repository> tie_break_set()
{
    return {
        make_repository("beta",  "aaa",  5000, 300, "C++",  "2026-10-10T08:30:00Z"),
        make_repository("gamma", "x",    8000, 300, "Rust", "2026-09-01T00:00:00Z"),
        make_repository("alpha", "zeta", 5000, 800, "C++",  "2026-10-01T12:00:00Z"),
        make_repository("delta", "y",    4999, 50,  "C++",  "2026-10-18T03:10:00Z"),
        make_repository("alpha", "mid",  5000, 120, "",     "2026-10-18T03:10:00Z"),
    };
}
