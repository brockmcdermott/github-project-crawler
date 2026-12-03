#include "repository_json_codec.h"

#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

int failures = 0;
const std::filesystem::path fixture_directory{TEST_FIXTURE_DIR};
const RepositoryJsonCodec codec;

void expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void expect_read_error(
    const std::filesystem::path& path,
    std::string_view expected_message,
    std::string_view test_name)
{
    try {
        static_cast<void>(codec.read(path));
        expect(false, test_name);
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        expect(message.find(expected_message) != std::string::npos, test_name);
        expect(message.find(path.string()) != std::string::npos,
               "codec error identifies the dataset path");
    }
}

void test_valid_dataset()
{
    const auto repositories = codec.read(fixture_directory / "repositories.json");

    expect(repositories.size() == 3, "valid dataset loads every repository");

    const Repository& repository = repositories.front();
    expect(repository.owner == "alpha", "owner is loaded");
    expect(repository.name == "cpp-tools", "name is loaded");
    expect(repository.description == "C++ developer tools", "description is loaded");
    expect(repository.stars == 5000, "stars are loaded");
    expect(repository.forks == 400, "forks are loaded");
    expect(repository.language == "C++", "language is loaded");
    expect(repository.size == 1200, "size is loaded");
    expect(repository.updated_at == "2026-10-10T12:00:00Z", "update time is loaded");
    expect(repository.url == "https://github.com/alpha/cpp-tools", "URL is loaded");
}

void test_invalid_datasets()
{
    expect_read_error(
        fixture_directory / "does-not-exist.json",
        "Cannot open repository dataset",
        "missing file is rejected");
    expect_read_error(
        fixture_directory / "malformed.json",
        "Invalid repository dataset",
        "malformed JSON is rejected");
    expect_read_error(
        fixture_directory / "non_array.json",
        "must be a JSON array",
        "non-array root is rejected");
    expect_read_error(
        fixture_directory / "missing_field.json",
        "missing field",
        "missing repository field is rejected");
    expect_read_error(
        fixture_directory / "wrong_type.json",
        "has the wrong type",
        "incorrect repository field type is rejected");
}

void test_write_empty_vector()
{
    std::ostringstream out;
    codec.write({}, out);
    expect(out.str() == "[]\n", "writing an empty vector produces exactly []");
}

void test_round_trip()
{
    std::vector<Repository> original = {
        {"alpha", "cpp-tools", "C++ developer tools", 5000, 400, "C++", 1200,
         "2026-10-10T12:00:00Z", "https://github.com/alpha/cpp-tools"},
        {"beta", "empty-fields", "", 10, 2, "", 50,
         "2026-01-01T00:00:00Z", "https://github.com/beta/empty-fields"},
    };

    std::ostringstream out;
    codec.write(original, out);

    std::istringstream in(out.str());
    const auto round_tripped = codec.read(in, "round trip");

    expect(round_tripped.size() == original.size(), "round trip preserves repository count");
    for (std::size_t i = 0; i < original.size(); ++i) {
        expect(round_tripped[i].owner == original[i].owner, "round trip preserves owner");
        expect(round_tripped[i].name == original[i].name, "round trip preserves name");
        expect(round_tripped[i].description == original[i].description,
               "round trip preserves description, including empty strings");
        expect(round_tripped[i].stars == original[i].stars, "round trip preserves stars");
        expect(round_tripped[i].forks == original[i].forks, "round trip preserves forks");
        expect(round_tripped[i].language == original[i].language,
               "round trip preserves language, including empty strings");
        expect(round_tripped[i].size == original[i].size, "round trip preserves size");
        expect(round_tripped[i].updated_at == original[i].updated_at,
               "round trip preserves updated_at");
        expect(round_tripped[i].url == original[i].url, "round trip preserves url");
    }
}

} // namespace

int main()
{
    test_valid_dataset();
    test_invalid_datasets();
    test_write_empty_vector();
    test_round_trip();

    if (failures == 0) {
        std::cout << "All repository JSON codec tests passed.\n";
    }

    return failures == 0 ? 0 : 1;
}
