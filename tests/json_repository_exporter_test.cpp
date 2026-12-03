#include "json_repository_exporter.h"
#include "repository_json_codec.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

std::string read_file(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

std::filesystem::path make_temp_dir(std::string_view name)
{
    const auto dir = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}

void test_empty_vector_writes_empty_array()
{
    RepositoryJsonCodec codec;
    JsonRepositoryExporter exporter(codec);
    const auto dir = make_temp_dir("json_repository_exporter_test_empty");
    const auto path = dir / "selected.json";

    exporter.save({}, path);

    expect(read_file(path) == "[]\n", "an empty vector writes exactly []");

    std::filesystem::remove_all(dir);
}

void test_missing_parent_directory_throws()
{
    RepositoryJsonCodec codec;
    JsonRepositoryExporter exporter(codec);
    const auto missing_dir = std::filesystem::temp_directory_path() / "json_repository_exporter_missing_dir";
    std::filesystem::remove_all(missing_dir);
    const auto path = missing_dir / "selected.json";

    bool threw = false;
    try {
        exporter.save({}, path);
    } catch (const std::runtime_error& error) {
        threw = true;
        const std::string message = error.what();
        expect(message.find(path.string()) != std::string::npos,
               "missing-parent-directory error names the path");
    }
    expect(threw, "a missing parent directory throws");
}

void test_read_only_directory_throws()
{
    RepositoryJsonCodec codec;
    JsonRepositoryExporter exporter(codec);
    const auto dir = make_temp_dir("json_repository_exporter_test_readonly");
    std::filesystem::permissions(
        dir, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);

    const auto path = dir / "selected.json";

    bool threw = false;
    try {
        exporter.save({}, path);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    expect(threw, "a read-only directory throws");

    std::filesystem::permissions(dir, std::filesystem::perms::owner_all);
    std::filesystem::remove_all(dir);
}

void test_existing_file_unchanged_after_failed_save()
{
    RepositoryJsonCodec codec;
    JsonRepositoryExporter exporter(codec);
    const auto dir = make_temp_dir("json_repository_exporter_test_unchanged");
    const auto path = dir / "selected.json";

    {
        std::ofstream existing(path);
        existing << "[\"pre-existing content\"]";
    }
    const std::string original_contents = read_file(path);

    std::filesystem::permissions(
        dir, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);

    try {
        exporter.save({}, path);
    } catch (const std::runtime_error&) {
        // expected; the point of this test is what happens to the existing file
    }

    std::filesystem::permissions(dir, std::filesystem::perms::owner_all);

    expect(read_file(path) == original_contents,
           "an existing destination file is left byte-for-byte unchanged after a failed save");

    std::filesystem::remove_all(dir);
}

} // namespace

int main()
{
    test_empty_vector_writes_empty_array();
    test_missing_parent_directory_throws();
    test_read_only_directory_throws();
    test_existing_file_unchanged_after_failed_save();

    if (failures == 0) {
        std::cout << "All JSON repository exporter tests passed.\n";
    }

    return failures == 0 ? 0 : 1;
}
