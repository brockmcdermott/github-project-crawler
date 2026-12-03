#include "json_repository_source.h"
#include "repository_json_codec.h"
#include "repository_source.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

int failures = 0;
const std::filesystem::path fixture_directory{TEST_FIXTURE_DIR};

void expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void expect_load_error(
    const std::filesystem::path& path,
    std::string_view expected_message,
    std::string_view test_name)
{
    RepositoryJsonCodec codec;
    JsonRepositorySource source(codec, path);

    try {
        static_cast<void>(source.load());
        expect(false, test_name);
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        expect(message.find(expected_message) != std::string::npos, test_name);
        expect(message.find(path.string()) != std::string::npos,
               "source error identifies the dataset path");
    }
}

void test_valid_dataset()
{
    RepositoryJsonCodec codec;
    JsonRepositorySource source(codec, fixture_directory / "repositories.json");

    std::unique_ptr<IRepositorySource> as_interface =
        std::make_unique<JsonRepositorySource>(codec, fixture_directory / "repositories.json");

    const auto direct = source.load();
    const auto through_interface = as_interface->load();

    expect(direct.size() == 3, "load() returns every repository in the fixture");
    expect(through_interface.size() == direct.size(),
           "load() through IRepositorySource matches the direct call");

    expect(direct.front().owner == "alpha", "owner is loaded");
    expect(direct.front().name == "cpp-tools", "name is loaded");
}

void test_invalid_datasets()
{
    expect_load_error(
        fixture_directory / "does-not-exist.json",
        "Cannot open repository dataset",
        "missing file is rejected");
    expect_load_error(
        fixture_directory / "malformed.json",
        "Invalid repository dataset",
        "malformed JSON is rejected");
    expect_load_error(
        fixture_directory / "non_array.json",
        "must be a JSON array",
        "non-array root is rejected");
    expect_load_error(
        fixture_directory / "missing_field.json",
        "missing field",
        "missing repository field is rejected");
    expect_load_error(
        fixture_directory / "wrong_type.json",
        "has the wrong type",
        "incorrect repository field type is rejected");
}

} // namespace

int main()
{
    test_valid_dataset();
    test_invalid_datasets();

    if (failures == 0) {
        std::cout << "All JSON repository source tests passed.\n";
    }

    return failures == 0 ? 0 : 1;
}
