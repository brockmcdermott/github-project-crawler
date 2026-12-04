#pragma once

#include "collection_options.h"
#include "github_request.h"

#include <optional>
#include <string>
#include <string_view>

class GitHubClient {
public:
    static GitHubRequest build_request(
        const CollectionOptions& options,
        std::optional<std::string_view> token);

    std::string search(const CollectionOptions& options) const;
};
