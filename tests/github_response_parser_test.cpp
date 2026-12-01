#include "github_response_parser.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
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

std::string read_fixture(std::string_view filename)
{
    const std::filesystem::path path =
        std::filesystem::path(TEST_FIXTURE_DIR) / filename;
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("could not open test fixture: " + path.string());
    }

    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

template <typename Function>
void expect_runtime_error(
    Function&& function,
    std::string_view expected_text,
    std::string_view message)
{
    try {
        function();
        expect(false, message);
    } catch (const std::runtime_error& error) {
        expect(
            std::string_view(error.what()).find(expected_text) != std::string_view::npos,
            std::string(message) + " includes a useful error message");
    } catch (...) {
        expect(false, std::string(message) + " throws std::runtime_error");
    }
}

void test_valid_response()
{
    const GitHubResponseParser parser;
    const auto repositories = parser.parse(read_fixture("github_search_response.json"));

    expect(repositories.size() == 2, "two GitHub items are parsed");
    if (repositories.size() != 2) {
        return;
    }

    const Repository& complete = repositories[0];
    expect(complete.owner == "octocat", "owner.login is mapped");
    expect(complete.name == "hello-world", "name is mapped");
    expect(complete.description == "A complete repository", "description is mapped");
    expect(complete.stars == 5000, "stargazers_count is mapped");
    expect(complete.forks == 750, "forks_count is mapped");
    expect(complete.language == "C++", "language is mapped");
    expect(complete.size == 2048, "size is mapped");
    expect(
        complete.updated_at == "2026-11-20T10:30:00Z",
        "updated_at is mapped");
    expect(
        complete.url == "https://github.com/octocat/hello-world",
        "html_url is mapped");

    const Repository& nullable = repositories[1];
    expect(nullable.description.empty(), "null description becomes an empty string");
    expect(nullable.language.empty(), "null language becomes an empty string");
    expect(nullable.owner == "usu-cs", "second owner is mapped");
    expect(nullable.name == "crawler", "second name is mapped");
}

void test_missing_items()
{
    const GitHubResponseParser parser;
    expect_runtime_error(
        [&] { parser.parse(read_fixture("github_no_items.json")); },
        "items",
        "a response without items is rejected");
}

void test_invalid_json()
{
    const GitHubResponseParser parser;
    expect_runtime_error(
        [&] { parser.parse("{not valid JSON]"); },
        "invalid JSON",
        "invalid JSON is rejected");
}

void test_items_must_be_an_array()
{
    const GitHubResponseParser parser;
    expect_runtime_error(
        [&] { parser.parse(R"({"items": {}})"); },
        "array",
        "a non-array items field is rejected");
}

} // namespace

int main()
{
    test_valid_response();
    test_missing_items();
    test_invalid_json();
    test_items_must_be_an_array();

    if (failures == 0) {
        std::cout << "All GitHub response parser tests passed.\n";
    }

    return failures == 0 ? 0 : 1;
}
