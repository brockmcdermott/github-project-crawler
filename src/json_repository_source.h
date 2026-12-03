#pragma once

#include "repository.h"
#include "repository_json_codec.h"
#include "repository_source.h"

#include <filesystem>
#include <vector>

class JsonRepositorySource final : public IRepositorySource {
public:
    JsonRepositorySource(RepositoryJsonCodec& codec, std::filesystem::path input_path);

    std::vector<Repository> load() override;

private:
    RepositoryJsonCodec& codec_;
    std::filesystem::path input_path_;
};
