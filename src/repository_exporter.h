#pragma once

#include "repository.h"

#include <filesystem>
#include <vector>

class IRepositoryExporter {
public:
    virtual ~IRepositoryExporter() = default;

    virtual void save(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const = 0;
};
