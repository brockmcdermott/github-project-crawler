#pragma once

#include "repository.h"

#include <string>
#include <vector>

class GitHubResponseParser {
public:
    std::vector<Repository> parse(const std::string& body) const;
};
