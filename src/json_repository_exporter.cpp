#include "json_repository_exporter.h"

#include <fstream>
#include <stdexcept>
#include <system_error>

JsonRepositoryExporter::JsonRepositoryExporter(RepositoryJsonCodec& codec)
    : codec_(codec)
{
}

void JsonRepositoryExporter::save(
    const std::vector<Repository>& repositories,
    const std::filesystem::path& path) const
{
    const std::filesystem::path temp_path = path.string() + ".tmp";

    {
        std::ofstream temp_file(temp_path);
        if (!temp_file) {
            throw std::runtime_error("Cannot open output file: " + path.string());
        }

        codec_.write(repositories, temp_file);
        temp_file.flush();

        if (!temp_file) {
            temp_file.close();
            std::filesystem::remove(temp_path);
            throw std::runtime_error("Failed while writing output file: " + path.string());
        }
    } // temp_file's destructor closes and flushes it to disk before we rename

    std::error_code error;
    std::filesystem::rename(temp_path, path, error);
    if (error) {
        std::filesystem::remove(temp_path);
        throw std::runtime_error(
            "Cannot save output file: " + path.string() + ": " + error.message());
    }
}
