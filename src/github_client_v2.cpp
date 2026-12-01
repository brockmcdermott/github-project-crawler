#include "github_client_v2.h"

#include <cstdlib>
#include <stdexcept>

#include <httplib.h>

GitHubRequest GitHubClient::build_request(
    const CollectionOptions& options,
    std::optional<std::string_view> token)
{
    GitHubRequest request;
    request.target = "/search/repositories?q="
        + httplib::encode_uri_component(options.query)
        + "&per_page=" + std::to_string(options.count)
        + "&sort=stars&order=desc";

    request.headers = {
        {"Accept", "application/vnd.github+json"},
        {"X-GitHub-Api-Version", "2026-03-10"},
        {"User-Agent", "cs3460-github-project-crawler"},
    };

    if (token.has_value()) {
        request.headers.emplace(
            "Authorization",
            "Bearer " + std::string(*token));
    }

    return request;
}

std::string GitHubClient::search(const CollectionOptions& options) const
{
    std::optional<std::string_view> token;
    if (const char* environment_token = std::getenv("GITHUB_TOKEN");
        environment_token != nullptr && environment_token[0] != '\0') {
        token = environment_token;
    }

    const GitHubRequest request = build_request(options, token);

    httplib::Client client("https://api.github.com");
    client.set_follow_location(true);
    client.set_connection_timeout(10);
    client.set_read_timeout(20);

    httplib::Headers headers;
    for (const auto& [name, value] : request.headers) {
        headers.emplace(name, value);
    }

    const httplib::Result result = client.Get(request.target, headers);
    if (!result) {
        throw std::runtime_error(
            "GitHub request failed: " + httplib::to_string(result.error()));
    }

    if (result->status != 200) {
        throw std::runtime_error(
            "GitHub API returned " + std::to_string(result->status)
            + ": " + result->body);
    }

    return result->body;
}
