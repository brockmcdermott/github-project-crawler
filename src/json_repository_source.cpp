#include "json_repository_source.h"

JsonRepositorySource::JsonRepositorySource(RepositoryJsonCodec& codec, std::filesystem::path input_path)
    : codec_(codec), input_path_(std::move(input_path))
{
}

std::vector<Repository> JsonRepositorySource::load()
{
    return codec_.read(input_path_);
}
