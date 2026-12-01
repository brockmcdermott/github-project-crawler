#pragma once

#include "collection_options.h"
#include "github_client_v2.h"
#include "github_response_parser.h"
#include "repository_source.h"

class GitHubRepositorySource final : public IRepositorySource {
public:
    GitHubRepositorySource(
        GitHubClient& client,
        GitHubResponseParser& parser,
        CollectionOptions options);

    std::vector<Repository> load() override;

private:
    GitHubClient& client_;
    GitHubResponseParser& parser_;
    CollectionOptions options_;
};
