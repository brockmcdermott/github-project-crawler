#pragma once

#include <cstddef>
#include <string>

struct CollectionOptions {
    std::string query{"stars:>1000"};
    std::size_t count{100};
};
