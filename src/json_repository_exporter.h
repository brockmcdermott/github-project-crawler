#pragma once

#include "repository.h"
#include "repository_exporter.h"
#include "repository_json_codec.h"

#include <filesystem>
#include <vector>

class JsonRepositoryExporter final : public IRepositoryExporter {
public:
    explicit JsonRepositoryExporter(RepositoryJsonCodec& codec);

    void save(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override;

private:
    RepositoryJsonCodec& codec_;
};
