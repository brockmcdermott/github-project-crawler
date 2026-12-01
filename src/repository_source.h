#pragma once

#include "repository.h"

#include <vector>

class IRepositorySource {
public:
    virtual ~IRepositorySource() = default;
    virtual std::vector<Repository> load() = 0;
};
