#include "crawler_application.h"
#include "github_client.h"
#include "github_repository_source.h"
#include "github_response_parser.h"
#include "json_repository_exporter.h"
#include "json_repository_source.h"
#include "repository_json_codec.h"

#include <iostream>
#include <memory>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

int main(int argc, char* argv[])
{
    std::vector<std::string_view> arguments;
    arguments.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
    for (int index = 1; index < argc; ++index) {
        arguments.emplace_back(argv[index]);
    }

    GitHubClient github_client;
    GitHubResponseParser github_parser;
    RepositoryJsonCodec json_codec;

    RepositorySourceFactory make_source =
        [&github_client, &github_parser, &json_codec](
            const ParsedCommand& command) -> std::unique_ptr<IRepositorySource> {
        if (const auto* options = std::get_if<CollectionOptions>(&command.options)) {
            return std::make_unique<GitHubRepositorySource>(
                github_client, github_parser, *options);
        }

        const auto& options = std::get<AnalysisOptions>(command.options);
        return std::make_unique<JsonRepositorySource>(json_codec, options.input_path);
    };

    CrawlerApplication application(
        std::move(make_source),
        std::make_unique<JsonRepositoryExporter>(json_codec),
        std::cout,
        std::cerr);

    return application.run(arguments);
}
