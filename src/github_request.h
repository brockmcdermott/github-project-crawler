#pragma once

#include <map>
#include <string>

struct GitHubRequest {
    std::string target;
    std::map<std::string, std::string> headers;
};
