#pragma once

// Test doubles from design.md §3: a fake IRepositorySource and a recording
// IRepositoryExporter. Each one writes into a plain struct the test owns, so the
// test can still inspect it after CrawlerApplication takes ownership of the fake.

#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "crawler_application.h"
#include "parsed_command.h"
#include "repository.h"
#include "repository_exporter.h"
#include "repository_source.h"

struct SourceScript {
    std::vector<Repository> repositories;  // what load() returns
    std::optional<std::string> error;      // if set, load() throws runtime_error(error)

    int factory_calls = 0;
    int load_calls = 0;
    std::optional<ParsedCommand> last_command;  // what the factory was asked for
};

class FakeSource final : public IRepositorySource {
public:
    explicit FakeSource(SourceScript& script)
        : script_(script)
    {
    }

    std::vector<Repository> load() override
    {
        ++script_.load_calls;
        if (script_.error) {
            throw std::runtime_error(*script_.error);
        }
        return script_.repositories;
    }

private:
    SourceScript& script_;
};

inline RepositorySourceFactory fake_factory(SourceScript& script)
{
    return [&script](const ParsedCommand& command) -> std::unique_ptr<IRepositorySource> {
        ++script.factory_calls;
        script.last_command = command;
        return std::make_unique<FakeSource>(script);
    };
}

struct ExportRecord {
    std::optional<std::string> error;  // if set, save() throws runtime_error(error)

    int save_calls = 0;
    std::vector<Repository> repositories;
    std::filesystem::path path;
};

class RecordingExporter final : public IRepositoryExporter {
public:
    explicit RecordingExporter(ExportRecord& record)
        : record_(record)
    {
    }

    void save(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override
    {
        ++record_.save_calls;
        record_.repositories = repositories;
        record_.path = path;
        if (record_.error) {
            throw std::runtime_error(*record_.error);
        }
    }

private:
    ExportRecord& record_;
};
