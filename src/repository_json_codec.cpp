#include "repository_json_codec.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace {

template <typename T>
T require_field(const nlohmann::json& item, const char* field_name, std::string_view source_name)
{
    if (!item.contains(field_name)) {
        throw std::runtime_error(
            "Invalid repository dataset '" + std::string(source_name) +
            "': missing field '" + field_name + "'");
    }

    try {
        return item.at(field_name).get<T>();
    } catch (const nlohmann::json::exception&) {
        throw std::runtime_error(
            "Invalid repository dataset '" + std::string(source_name) +
            "': field '" + field_name + "' has the wrong type");
    }
}

Repository repository_from_json(const nlohmann::json& item, std::string_view source_name)
{
    Repository repository;
    repository.owner = require_field<std::string>(item, "owner", source_name);
    repository.name = require_field<std::string>(item, "name", source_name);
    repository.description = require_field<std::string>(item, "description", source_name);
    repository.stars = require_field<std::uint64_t>(item, "stars", source_name);
    repository.forks = require_field<std::uint64_t>(item, "forks", source_name);
    repository.language = require_field<std::string>(item, "language", source_name);
    repository.size = require_field<std::uint64_t>(item, "size", source_name);
    repository.updated_at = require_field<std::string>(item, "updated_at", source_name);
    repository.url = require_field<std::string>(item, "url", source_name);
    return repository;
}

} // namespace

std::vector<Repository> RepositoryJsonCodec::read(std::istream& in, std::string_view source_name) const
{
    nlohmann::json root;

    try {
        in >> root;
    } catch (const nlohmann::json::exception& error) {
        throw std::runtime_error(
            "Invalid repository dataset '" + std::string(source_name) + "': " + error.what());
    }

    if (!root.is_array()) {
        throw std::runtime_error(
            "Repository dataset '" + std::string(source_name) + "' must be a JSON array");
    }

    std::vector<Repository> repositories;
    repositories.reserve(root.size());

    for (const nlohmann::json& item : root) {
        repositories.push_back(repository_from_json(item, source_name));
    }

    return repositories;
}

std::vector<Repository> RepositoryJsonCodec::read(const std::filesystem::path& path) const
{
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open repository dataset: " + path.string());
    }

    return read(input, path.string());
}

void RepositoryJsonCodec::write(const std::vector<Repository>& repositories, std::ostream& out) const
{
    auto array = nlohmann::json::array();
    for (const Repository& repository : repositories) {
        array.push_back({
            {"owner", repository.owner},
            {"name", repository.name},
            {"description", repository.description},
            {"stars", repository.stars},
            {"forks", repository.forks},
            {"language", repository.language},
            {"size", repository.size},
            {"updated_at", repository.updated_at},
            {"url", repository.url},
        });
    }
    out << array.dump(2) << '\n';
}
