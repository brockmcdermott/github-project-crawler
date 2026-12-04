#include "crawler_application.h"

#include <stdexcept>
#include <utility>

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
    // TODO (D3)
    (void)arguments;
    throw std::logic_error("not implemented: CrawlerApplication::run");
}

int CrawlerApplication::run_collection(
    const CollectionOptions& options,
    IRepositorySource& source)
{
    // TODO (D3)
    (void)options;
    (void)source;
    throw std::logic_error("not implemented: CrawlerApplication::run_collection");
}

int CrawlerApplication::run_analysis(
    const AnalysisOptions& options,
    IRepositorySource& source)
{
    // TODO (D3)
    (void)options;
    (void)source;
    throw std::logic_error("not implemented: CrawlerApplication::run_analysis");
}

const SortStrategy& CrawlerApplication::select_strategy(const std::string& sort_key) const
{
    // TODO (D3): design.md "Optional Bonus: Strategy Pattern" shows this one.
    (void)sort_key;
    throw std::logic_error("not implemented: CrawlerApplication::select_strategy");
}
