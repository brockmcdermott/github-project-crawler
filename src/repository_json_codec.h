#pragma once

#include "repository.h"

#include <filesystem>
#include <istream>
#include <ostream>
#include <string_view>
#include <vector>

class RepositoryJsonCodec {
public:
    std::vector<Repository> read(std::istream& in, std::string_view source_name) const;
    std::vector<Repository> read(const std::filesystem::path& path) const;

    void write(const std::vector<Repository>& repositories, std::ostream& out) const;
};
