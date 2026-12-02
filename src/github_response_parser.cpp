#include "github_response_parser.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace {

using json = nlohmann::json;

std::string nullable_string(const json& value)
{
    return value.is_null() ? std::string{} : value.get<std::string>();
}

} // namespace

std::vector<Repository> GitHubResponseParser::parse(const std::string& body) const
{
    json root;
    try {
        root = json::parse(body);
    } catch (const json::parse_error& error) {
        throw std::runtime_error(
            "GitHub response contains invalid JSON: " + std::string(error.what()));
    }

    if (!root.is_object()) {
        throw std::runtime_error("GitHub response must be a JSON object");
    }

    const auto items_iterator = root.find("items");
    if (items_iterator == root.end()) {
        throw std::runtime_error("GitHub response is missing the 'items' array");
    }
    if (!items_iterator->is_array()) {
        throw std::runtime_error("GitHub response field 'items' must be an array");
    }

    const json& items = *items_iterator;
    std::vector<Repository> repositories;
    repositories.reserve(items.size());

    for (std::size_t index = 0; index < items.size(); ++index) {
        try {
            const json& item = items.at(index);

            Repository repository;
            repository.owner = item.at("owner").at("login").get<std::string>();
            repository.name = item.at("name").get<std::string>();
            repository.description = nullable_string(item.at("description"));
            repository.stars = item.at("stargazers_count").get<std::uint64_t>();
            repository.forks = item.at("forks_count").get<std::uint64_t>();
            repository.language = nullable_string(item.at("language"));
            repository.size = item.at("size").get<std::uint64_t>();
            repository.updated_at = item.at("updated_at").get<std::string>();
            repository.url = item.at("html_url").get<std::string>();

            repositories.push_back(std::move(repository));
        } catch (const json::exception& error) {
            throw std::runtime_error(
                "GitHub response item " + std::to_string(index)
                + " is invalid: " + error.what());
        }
    }

    return repositories;
}
