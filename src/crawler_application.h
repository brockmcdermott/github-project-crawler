#pragma once

// CrawlerApplication (design.md §2.7). Coordinates the selected workflow;
// replaces the orchestration currently inside main().

#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "command_line_parser.h"
#include "parsed_command.h"
#include "repository_analyzer_v2.h"
#include "repository_exporter.h"
#include "repository_reporter.h"
#include "repository_source.h"
#include "sort_strategy.h"

using RepositorySourceFactory =
    std::function<std::unique_ptr<IRepositorySource>(const ParsedCommand&)>;

class CrawlerApplication {
public:
    CrawlerApplication(
        RepositorySourceFactory make_source,
        std::unique_ptr<IRepositoryExporter> exporter,
        std::ostream& out,
        std::ostream& err);

    // arguments excludes the program name. The single catch point for errors:
    //   - help:        print usage to out, return 0, never call make_source
    //   - any failure: write the exception message to err, return 1
    //   - success:     return 0
    int run(const std::vector<std::string_view>& arguments);

private:
    // load -> print_rows -> save to "repositories.json"
    int run_collection(
        const CollectionOptions& options,
        IRepositorySource& source);

    // load -> select strategy -> analyze -> print_summary + print_rows -> save
    // -> only then print "Exported N repositories to <path>"
    int run_analysis(
        const AnalysisOptions& options,
        IRepositorySource& source);

    const SortStrategy& select_strategy(const std::string& sort_key) const;

    CommandLineParser command_line_parser_;
    RepositoryAnalyzer analyzer_;
    RepositoryReporter reporter_;
    std::unique_ptr<IRepositoryExporter> exporter_;
    RepositorySourceFactory make_source_;
    std::ostream& out_;  // not in design.md's member list; needed to print usage and "Exported ..."
    std::ostream& err_;
};
