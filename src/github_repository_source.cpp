#include "github_repository_source.h"

#include <utility>

GitHubRepositorySource::GitHubRepositorySource(
    GitHubClient& client,
    GitHubResponseParser& parser,
    CollectionOptions options)
    : client_(client),
      parser_(parser),
      options_(std::move(options))
{
}

std::vector<Repository> GitHubRepositorySource::load()
{
    return parser_.parse(client_.search(options_));
}
