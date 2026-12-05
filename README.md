# GitHub Project Crawler

## Project Topic

GitHub Project Crawler is a C++ command-line application that collects public
repository metadata from GitHub and analyzes saved repository datasets.

## Team

| Role | Full Name | A-Number | USU Email |
| --- | --- | --- | --- |
| Team Leader | Brock McDermott | A02370118 | a02370118@usu.edu |
| Programmer | Jameson Irwin | A02309411 | a02309411@aggies.usu.edu |
| Programmer | Kevin Silver | A02416055 | a02416055@usu.edu |

## Requirements

- C++20
- Clang/Clang++
- CMake 3.20 or newer
- Git
- OpenSSL
- Network access during the first build so CMake can download the pinned
  `cpp-httplib` and `nlohmann/json` dependencies

On macOS, install the command-line tools and dependencies with:

```bash
xcode-select --install
brew install cmake openssl
```

## Build Instructions

From the repository root:

```bash
./build.sh
```

The script selects `clang++`, configures CMake, and builds the complete project
in `build/`.

To verify the automated test suite:

```bash
ctest --test-dir build --output-on-failure
```

The suite is deterministic and does not contact the live GitHub API.

## Run Instructions

Display help for both modes:

```bash
./build/github_project_crawler --help
```

### Collection Mode

Run with the default query (`stars:>1000`) and collect up to 100 repositories:

```bash
./build/github_project_crawler
```

Supply one quoted GitHub repository search query:

```bash
./build/github_project_crawler 'language:C++ stars:>1000'
```

A successful collection prints the repositories and writes the same normalized
data to `repositories.json`.

Public GitHub data can be requested without authentication, but a token raises
the normal API rate limit:

```bash
export GITHUB_TOKEN='your-token-here'
./build/github_project_crawler
```

Never place a GitHub token in source code or commit it to the repository.

### Analysis Mode

Analysis mode reads a local normalized JSON dataset and performs:

```text
Load -> Filter -> Sort -> Top N -> Report -> Export
```

Example:

```bash
./build/github_project_crawler analyze \
  --input repositories.json \
  --min-stars 1000 \
  --language C++ \
  --sort forks \
  --top 5 \
  --output selected.json
```

Options:

```text
--input PATH       Dataset path (default: repositories.json)
--min-stars N      Inclusive minimum star count (default: 0)
--language NAME    Exact language match (default: any)
--sort KEY         stars, forks, or updated (default: stars)
--top N            Maximum selected repositories, N > 0 (default: 10)
--output PATH      Export path (default: selected.json)
-h, --help         Show help
```

Sorting is descending by the selected key, with owner and repository name used
as deterministic ascending tie-breakers. The printed rows and exported JSON
contain the same repositories in the same order. If no repositories match, the
output file contains an empty JSON array.

## Exit Status

- `0`: help displayed or the requested workflow completed successfully
- `1`: invalid arguments, network/API failure, malformed input, or output error

Errors are written to standard error. A failed load does not create an output
file, and the exporter uses a temporary file so a failed write does not replace
an existing valid result.

## Implementation

`CrawlerApplication` coordinates both workflows through injected
`IRepositorySource` and `IRepositoryExporter` interfaces. Collection uses
`GitHubRepositorySource`; analysis uses `JsonRepositorySource` and
`RepositoryAnalyzer`. Runtime-selectable `SortStrategy` implementations provide
stars, forks, and updated-time ordering. See [design.md](design.md) for the
complete architecture and evaluation results.
