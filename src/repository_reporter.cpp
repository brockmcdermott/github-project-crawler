#include "repository_reporter.h"

#include <stdexcept>

RepositoryReporter::RepositoryReporter(std::ostream& out)
    : out_(out)
{
}

void RepositoryReporter::print_summary(
    const AnalysisOptions& options,
    std::size_t loaded_count,
    std::size_t selected_count) const
{
    // TODO (D2): port Reporter::print_summary from reporter.cpp, writing to out_.
    (void)options;
    (void)loaded_count;
    (void)selected_count;
    throw std::logic_error("not implemented: RepositoryReporter::print_summary");
}

void RepositoryReporter::print_rows(const std::vector<Repository>& repositories) const
{
    // TODO (D2): port Reporter::print_rows from reporter.cpp, writing to out_.
    (void)repositories;
    throw std::logic_error("not implemented: RepositoryReporter::print_rows");
}
