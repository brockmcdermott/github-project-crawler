#include "collection_options.h"
#include "github_client_v2.h"

#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void expect_header(
    const GitHubRequest& request,
    std::string_view name,
    std::string_view expected_value)
{
    const auto header = request.headers.find(std::string(name));
    expect(header != request.headers.end(), std::string(name) + " header is present");
    if (header != request.headers.end()) {
        expect(
            header->second == expected_value,
            std::string(name) + " header has the expected value");
    }
}

void test_request_with_token()
{
    CollectionOptions options;
    options.query = "language:C++ stars:>500";
    options.count = 25;

    const GitHubRequest request = GitHubClient::build_request(
        options,
        std::string_view{"placeholder"});

    expect(
        request.target
            == "/search/repositories?q=language%3AC%2B%2B%20stars%3A%3E500"
               "&per_page=25&sort=stars&order=desc",
        "request target contains the encoded query, count, sort, and order");
    expect_header(request, "Accept", "application/vnd.github+json");
    expect_header(request, "X-GitHub-Api-Version", "2026-03-10");
    expect_header(request, "User-Agent", "cs3460-github-project-crawler");
    expect_header(request, "Authorization", "Bearer placeholder");
}

void test_request_without_token()
{
    CollectionOptions options;
    options.query = "language:C++ stars:>500";
    options.count = 25;

    const GitHubRequest request = GitHubClient::build_request(
        options,
        std::nullopt);

    expect(
        request.headers.find("Authorization") == request.headers.end(),
        "request without a token omits Authorization");
    expect_header(request, "Accept", "application/vnd.github+json");
    expect_header(request, "X-GitHub-Api-Version", "2026-03-10");
    expect_header(request, "User-Agent", "cs3460-github-project-crawler");
}

} // namespace

int main()
{
    test_request_with_token();
    test_request_without_token();

    if (failures == 0) {
        std::cout << "All GitHub request tests passed.\n";
    }

    return failures == 0 ? 0 : 1;
}
