#include "crawler_application.h"

#include <stdexcept>
#include <utility>
#include <variant>

CrawlerApplication::CrawlerApplication(
    RepositorySourceFactory make_source,
    std::unique_ptr<IRepositoryExporter> exporter,
    std::ostream& out,
    std::ostream& err)
    : reporter_(out)
    , exporter_(std::move(exporter))
    , make_source_(std::move(make_source))
    , out_(out)
    , err_(err)
{
}

int CrawlerApplication::run(const std::vector<std::string_view>& arguments)
{
    try {
        const ParsedCommand command = command_line_parser_.parse(arguments);

        if (command.show_help) {
            out_ << command_line_parser_.usage();
            return 0;
        }

        const std::unique_ptr<IRepositorySource> source = make_source_(command);

        if (const auto* collection_options = std::get_if<CollectionOptions>(&command.options)) {
            return run_collection(*collection_options, *source);
        }

        const auto& analysis_options = std::get<AnalysisOptions>(command.options);
        return run_analysis(analysis_options, *source);
    } catch (const std::exception& error) {
        err_ << error.what() << '\n';
        return 1;
    }
}

int CrawlerApplication::run_collection(
    const CollectionOptions& options,
    IRepositorySource& source)
{
    (void)options;  // the query/count were already baked into the source by the factory

    const std::vector<Repository> repositories = source.load();

    reporter_.print_rows(repositories);
    exporter_->save(repositories, "repositories.json");
    out_ << "Saved " << repositories.size() << " repositories to repositories.json\n";

    return 0;
}

int CrawlerApplication::run_analysis(
    const AnalysisOptions& options,
    IRepositorySource& source)
{
    const std::vector<Repository> loaded = source.load();
    const SortStrategy& strategy = select_strategy(options.sort_key);
    const std::vector<Repository> selected = analyzer_.analyze(loaded, options, strategy);

    reporter_.print_summary(options, loaded.size(), selected.size());
    reporter_.print_rows(selected);

    exporter_->save(selected, options.output_path);
    out_ << "Exported " << selected.size() << " repositories to " << options.output_path.string() << '\n';

    return 0;
}

const SortStrategy& CrawlerApplication::select_strategy(const std::string& sort_key) const
{
    static const StarsSortStrategy by_stars;
    static const ForksSortStrategy by_forks;
    static const UpdatedSortStrategy by_updated;

    if (sort_key == "stars") {
        return by_stars;
    }
    if (sort_key == "forks") {
        return by_forks;
    }
    if (sort_key == "updated") {
        return by_updated;
    }
    throw std::invalid_argument("unsupported sort key: " + sort_key);
}
