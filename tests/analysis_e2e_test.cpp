// T16 and T17: end-to-end checks against the production executable.

#include "test_support.h"

#include <nlohmann/json.hpp>

#include <sys/wait.h>
#include <unistd.h>

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#ifndef CRAWLER_EXE
#error "CRAWLER_EXE must be defined by CMake"
#endif
#ifndef TEST_FIXTURE_DIR
#error "TEST_FIXTURE_DIR must be defined by CMake"
#endif

using namespace test_support;

namespace {

namespace fs = std::filesystem;
using json = nlohmann::json;

class ScopedTempDirectory {
public:
    explicit ScopedTempDirectory(std::string_view label)
    {
        static std::size_t sequence = 0;
        do {
            path_ = fs::temp_directory_path()
                / ("github_crawler_" + std::string(label) + "_"
                    + std::to_string(::getpid()) + "_" + std::to_string(sequence++));
        } while (fs::exists(path_));
        fs::create_directories(path_);
    }

    ~ScopedTempDirectory()
    {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

std::string read_all(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

std::string shell_quote(std::string_view value)
{
    std::string quoted{"'"};
    for (const char character : value) {
        if (character == '\'') {
            quoted += "'\"'\"'";
        } else {
            quoted += character;
        }
    }
    quoted += '\'';
    return quoted;
}

struct RunResult {
    int exit_code{-1};
    std::string out;
    std::string err;
};

RunResult run_crawler(
    const fs::path& working_directory,
    const std::vector<std::string>& arguments)
{
    const fs::path stdout_path = working_directory / "stdout.txt";
    const fs::path stderr_path = working_directory / "stderr.txt";
    fs::remove(stdout_path);
    fs::remove(stderr_path);

    std::string command = "cd " + shell_quote(working_directory.string())
        + " && " + shell_quote(CRAWLER_EXE);
    for (const std::string& argument : arguments) {
        command += " " + shell_quote(argument);
    }
    command += " > " + shell_quote(stdout_path.string())
        + " 2> " + shell_quote(stderr_path.string());

    const int status = std::system(command.c_str());

    RunResult result;
    if (status != -1 && WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    }
    result.out = read_all(stdout_path);
    result.err = read_all(stderr_path);
    return result;
}

std::vector<std::string> printed_ids(const std::string& output)
{
    std::vector<std::string> ids;
    std::istringstream lines(output);
    std::string line;
    while (std::getline(lines, line)) {
        const std::size_t first = line.find_first_not_of(' ');
        if (first == std::string::npos
            || !std::isdigit(static_cast<unsigned char>(line[first]))) {
            continue;
        }

        const std::size_t marker = line.find(". ", first);
        if (marker == std::string::npos) {
            continue;
        }

        std::istringstream row(line.substr(marker + 2));
        std::string id;
        row >> id;
        ids.push_back(id);
    }
    return ids;
}

std::vector<std::string> exported_ids(const json& repositories)
{
    std::vector<std::string> ids;
    for (const json& repository : repositories) {
        ids.push_back(
            repository.at("owner").get<std::string>() + "/"
            + repository.at("name").get<std::string>());
    }
    return ids;
}

void expect_all_fields(const json& repositories)
{
    for (const json& repository : repositories) {
        for (const char* field : {
                 "owner", "name", "description", "stars", "forks",
                 "language", "size", "updated_at", "url"}) {
            expect(repository.contains(field), "T16: every exported repository has all nine fields");
        }
    }
}

void test_t16_end_to_end_analysis_is_deterministic()
{
    ScopedTempDirectory temporary("t16");
    const fs::path input_path = temporary.path() / "repositories.json";
    const fs::path output_path = temporary.path() / "selected.json";
    fs::copy_file(
        fs::path(TEST_FIXTURE_DIR) / "repositories.json",
        input_path,
        fs::copy_options::overwrite_existing);

    const std::vector<std::string> arguments{
        "analyze",
        "--input", input_path.string(),
        "--min-stars", "5000",
        "--language", "C++",
        "--sort", "forks",
        "--top", "5",
        "--output", output_path.string(),
    };

    const RunResult first = run_crawler(temporary.path(), arguments);
    expect(first.exit_code == 0, "T16: production analysis exits 0");
    expect(first.err.empty(), "T16: successful analysis writes nothing to stderr");
    expect(fs::exists(output_path), "T16: selected.json is created");

    const json exported = json::parse(read_all(output_path));
    expect(exported.is_array(), "T16: selected.json is a JSON array");
    expect(exported.size() <= 5, "T16: at most five repositories are selected");
    expect_all_fields(exported);

    for (std::size_t index = 0; index < exported.size(); ++index) {
        expect(exported[index].at("stars").get<std::uint64_t>() >= 5000,
            "T16: every repository meets the inclusive star filter");
        expect(exported[index].at("language") == "C++",
            "T16: every repository matches the language filter");
        if (index != 0) {
            expect(
                exported[index - 1].at("forks").get<std::uint64_t>()
                    >= exported[index].at("forks").get<std::uint64_t>(),
                "T16: repositories are sorted by forks descending");
        }
    }

    expect(
        printed_ids(first.out) == exported_ids(exported),
        "T16: printed and exported repositories match in order");
    expect(contains(first.out, "Repositories loaded: 3"),
        "T16: summary reports the loaded count");
    expect(contains(first.out, "Repositories Selected: 1"),
        "T16: summary reports the selected count");

    const std::string first_bytes = read_all(output_path);
    const RunResult second = run_crawler(temporary.path(), arguments);
    expect(second.exit_code == 0, "T16: repeated production analysis exits 0");
    expect(second.err.empty(), "T16: repeated analysis writes nothing to stderr");
    expect(read_all(output_path) == first_bytes,
        "T16: repeated analysis produces byte-identical JSON");
    expect(second.out == first.out,
        "T16: repeated analysis produces deterministic terminal output");
}

void test_t17_failures_create_no_results()
{
    ScopedTempDirectory temporary("t17");
    const fs::path selected_path = temporary.path() / "selected.json";
    const fs::path repositories_path = temporary.path() / "repositories.json";
    const fs::path missing_path = temporary.path() / "missing.json";

    const RunResult missing = run_crawler(
        temporary.path(),
        {"analyze", "--input", missing_path.string()});
    expect(missing.exit_code == 1, "T17: missing input exits 1");
    expect(missing.out.empty(), "T17: missing input writes nothing to stdout");
    expect(contains(missing.err, missing_path.string()),
        "T17: missing-input error names the path");
    expect(!fs::exists(selected_path) && !fs::exists(repositories_path),
        "T17: missing input creates no result files");

    const RunResult unknown = run_crawler(
        temporary.path(),
        {"analyze", "--unknown"});
    expect(unknown.exit_code == 1, "T17: unknown option exits 1");
    expect(unknown.out.empty(), "T17: unknown option writes nothing to stdout");
    expect(contains(unknown.err, "--unknown"),
        "T17: parse error names the unknown option");
    expect(!fs::exists(selected_path) && !fs::exists(repositories_path),
        "T17: unknown option creates no result files");
}

} // namespace

int main()
{
    run_test(
        "test_t16_end_to_end_analysis_is_deterministic",
        test_t16_end_to_end_analysis_is_deterministic);
    run_test(
        "test_t17_failures_create_no_results",
        test_t17_failures_create_no_results);
    return finish("analysis end-to-end");
}
