# Milestone 4 Task Breakdown

> **Status:** Complete. This file preserves the team's implementation plan; the
> final architecture, design changes, and evaluation results are recorded in
> [design.md](design.md).

This splits the refactoring in [design.md](design.md) into tasks that three people can build at the same time without waiting on each other.

## What the plan actually asks for

The program already works. The job is to **rebuild it as classes** (design.md §2) and **write tests T1–T17** (design.md §3). Most of the logic already exists in `src/`. You will mostly move it into the new classes, not write it from scratch.

| Old code (today) | New class (design.md) | Tree |
| --- | --- | --- |
| `SearchOptions` | `CollectionOptions` | P0 |
| `parse_command_line` + `parse_analysis_command_line` | `CommandLineParser` | D |
| `GitHubClient::search_repositories` | `GitHubRequest`, `GitHubClient` | A |
| `RepositoryParser` | `GitHubResponseParser` | A |
| *(new)* | `GitHubRepositorySource` | A |
| `DataLoader` + `JsonExporter::to_json` + `RepositoryStore::save` | `RepositoryJsonCodec` | B |
| *(new)* | `JsonRepositorySource`, `JsonRepositoryExporter` | B |
| `compare_by_*`, `sort_repositories` | `SortStrategy` + 3 strategies | C |
| `filter_repositories`, `select_top_n` | `RepositoryAnalyzer` | C |
| `Reporter::` namespace, `RepositoryStore::print` | `RepositoryReporter` | D |
| the body of `main()` | `CrawlerApplication` | D |
| `main()` | small composition root | Integration |

## The dependency forest

```mermaid
graph BT
    P0["P0 Contracts<br/>(one person, ~45 min)"]

    subgraph A["Tree A: GitHub acquisition"]
        A1[A1 GitHubRequest + build_request] --> A3[A3 GitHubClient::search]
        A3 --> A4[A4 GitHubRepositorySource]
        A2[A2 GitHubResponseParser] --> A4
    end

    subgraph B["Tree B: Local JSON"]
        B1[B1 Codec read] --> B3[B3 JsonRepositorySource]
        B2[B2 Codec write] --> B4[B4 JsonRepositoryExporter]
    end

    subgraph CD["Tree C+D: Analysis and application"]
        C1[C1 SortStrategy x3] --> C2[C2 RepositoryAnalyzer]
        D1[D1 CommandLineParser] --> D3[D3 CrawlerApplication]
        D2[D2 RepositoryReporter] --> D3
        C2 --> D3
    end

    P0 --> A4
    P0 --> B3
    P0 --> B4
    P0 --> D1
    P0 --> D3

    A4 --> I[Integration: main, T15-T17, delete old code]
    B3 --> I
    B4 --> I
    D3 --> I
```

There are three phases:

1. **P0 Contracts.** One person spends about 45 minutes on it, and everyone else reviews and merges it first. It contains only declarations that design.md already spells out word for word. This is the only point where people have to sync before starting.
2. **Phase 1.** Three trees, one owner each. A tree only uses P0 and its own tasks, so no owner ever waits on another.
3. **Integration.** This step is small and has to come last, because `main()` is where everything connects. Whoever finishes their tree first takes it.

> **Why Integration can't be avoided:** `main()` has to construct the GitHub classes, the JSON classes, and `CrawlerApplication`. Nothing can make that independent of the other trees. What the plan *can* do is keep the join small and put it at the very end.

> **Why C and D share an owner:** `CrawlerApplication` (D3) constructs a real `RepositoryAnalyzer` (C2). If C belonged to someone else, D3 would have to wait for it. C is small (mostly existing comparators), so the owner of the combined tree still has a reasonable amount of work.

## Rules that keep the trees independent

1. **During Phase 1, only add new files.** Don't edit or delete anything already in `src/` or `tests/`. The old `main()` keeps building and working the whole time. Old code is removed during Integration.
   - Exception: the Tree D owner may add things to `analysis_options.*` and `search_options.*` because nobody else touches them. Don't remove the old functions yet.
2. **CMakeLists.txt:** P0 adds one marked block per tree (`# --- Tree A ---` and so on). Only add lines inside your own block. Any merge conflicts will then be trivial appends.
3. **Fixtures:** prefix new fixture files with your tree name (for example `tests/fixtures/github_*.json` for Tree A) so filenames never collide.
4. **Errors** (design.md §2.7): bad arguments `throw std::invalid_argument`; I/O, network and JSON failures `throw std::runtime_error`. The message must name the path, option or HTTP status. Never print to `std::cerr` inside a class, only in `CrawlerApplication::run()`.
5. **Tests** use the same tiny `expect(condition, message)` style the current tests use. One test executable per class.

---

## P0: Contracts (do this first, one person)

Copy these from design.md §2.2 and §2.7. No logic goes in this step.

- `src/collection_options.h`: `struct CollectionOptions { std::string query{"stars:>1000"}; std::size_t count{100}; };`
- `src/repository_source.h`: `class IRepositorySource` (pure virtual `load()`, virtual destructor)
- `src/repository_exporter.h`: `class IRepositoryExporter` (pure virtual `save(repos, path) const`, virtual destructor)
- `src/parsed_command.h`: `struct ParsedCommand { std::variant<CollectionOptions, AnalysisOptions> options; bool show_help = false; };`
- In `CMakeLists.txt`, add an `add_crawler_test(name sources...)` helper function that applies the C++20 setting, `src` include, the warning flags and nlohmann_json, and calls `add_test`. Then add empty `# --- Tree A/B/C+D/Integration ---` blocks below it.

**Done when:** the project still builds, every existing test still passes, and the change is merged to `main`.

---

## Tree A: GitHub acquisition

Requirements: R2, R3, R10. Tests: T5, T6.

**A1 – `GitHubRequest` and `GitHubClient::build_request()`** *(leaf)*
- New files: `src/github_request.h`, `src/github_client_v2.h/.cpp`. Name the class `GitHubClient` but put it in new files so the old one keeps building. Rename the files during Integration.
- `static GitHubRequest build_request(const CollectionOptions&, std::optional<std::string_view> token)` is a **pure** function: no network and no `getenv`.
- Target: `/search/repositories?q=<encoded>&per_page=<count>&sort=stars&order=desc`. Headers: `Accept`, `X-GitHub-Api-Version` and `User-Agent` always. Add `Authorization: Bearer <token>` only when a token is given.
- Reuse the path and header code from `src/github_client.cpp`.
- **T6 test:** query `language:C++ stars:>500` with count 25, once with token `"placeholder"` and once with `std::nullopt`.

**A2 – `GitHubResponseParser`** *(leaf)*
- New files: `src/github_response_parser.h/.cpp`. `std::vector<Repository> parse(const std::string& body) const`.
- Reuse `src/repository_parser.cpp`. What's different: invalid JSON or a missing `items` array must `throw std::runtime_error` with a clear message, not an nlohmann exception.
- New fixtures: `tests/fixtures/github_search_response.json` (2 items, one with `"description": null` and `"language": null`) and `github_no_items.json`.
- **T5 test.**

**A3 – `GitHubClient::search()`** *(needs A1)*
- `std::string search(const CollectionOptions&) const`: reads `GITHUB_TOKEN`, calls `build_request`, and performs the request with httplib.
- What's different from today: it returns `std::string` and **throws** `std::runtime_error("GitHub request failed: ...")` or `("GitHub API returned 401: <body>")` instead of printing and returning `nullopt`.
- No automated test, because the tests must never contact the network. Test it once by hand.

**A4 – `GitHubRepositorySource`** *(needs A2, A3, P0)*
- `final : public IRepositorySource`. It holds `GitHubClient&`, `GitHubResponseParser&` and a `CollectionOptions` value. `load()` returns `parser.parse(client.search(options))`.
- This is about 15 lines. It mostly checks that you understand references as members and `override`.

---

## Tree B: Local JSON

Requirements: R3, R4, R5, R9, R10. Tests: T7, T8, plus the file parts of T13 and T14(b, c).

**B1 – `RepositoryJsonCodec::read()`** *(leaf)*
- New files: `src/repository_json_codec.h/.cpp`. `std::vector<Repository> read(std::istream& in, std::string_view source_name) const`, plus a convenience overload that takes a `std::filesystem::path`.
- Reuse `src/data_loader.cpp`. Every error must include the path and say *what* was wrong: file not found, invalid JSON, top level is not an array, missing field `<name>`, or field `<name>` has the wrong type.

**B2 – `RepositoryJsonCodec::write()`** *(leaf)*
- `void write(const std::vector<Repository>&, std::ostream& out) const`. Reuse `JsonExporter::to_json` from `src/json_exporter.cpp`.
- An empty vector writes exactly `[]`.
- Test a round trip: `write` then `read` gives back the same values.

**B3 – `JsonRepositorySource`** *(needs B1, P0)*
- `final : public IRepositorySource`. It holds `RepositoryJsonCodec&` and a path. `load()` reads the file through the codec.
- **T7 and T8 tests** using the existing `tests/fixtures/*.json`. Check that each error message contains the path.

**B4 – `JsonRepositoryExporter`** *(needs B2, P0)*
- `final : public IRepositoryExporter`. `save()` writes to `<path>.tmp` in the same directory, closes and checks the stream, and only then calls `std::filesystem::rename` to the real path. On any failure, delete the temp file and throw an error that names the path.
- This is the most interesting C++ task in Tree B.
- **Tests** in a temp directory (`std::filesystem::temp_directory_path()`):
  - an empty vector produces `[]`
  - a missing parent directory throws
  - a read-only directory throws
  - an existing destination file is left **byte-for-byte unchanged** after a failed save

---

## Tree C+D: Analysis and application

Requirements: R1, R4, R6–R10. Tests: T1–T4, T9–T12, T13 (the run part), T14(a).

**C1 – `SortStrategy` and the three strategies** *(leaf)*
- New files: `src/sort_strategy.h/.cpp`. Abstract `SortStrategy` plus `StarsSortStrategy`, `ForksSortStrategy` and `UpdatedSortStrategy` (each `final`).
- Reuse the `compare_by_*` functions from `src/repository_analyzer.cpp`. Ties are broken by owner, then name, both ascending.
- Shared test data "Sample set S" is described in design.md §3. Put it in `tests/sample_set.h` so C2 and D3 can reuse it.
- **T10 test:** the reversed input must produce the same output order.

**C2 – `RepositoryAnalyzer`** *(needs C1)*
- New files: `src/repository_analyzer_v2.h/.cpp` (renamed during Integration). `analyze(const vector&, const AnalysisOptions&, const SortStrategy&) const` copies, filters, sorts, then truncates.
- Reuse `src/repository_filter.cpp` and `select_top_n`.
- **T9 and T11 tests.**

**D1 – `CommandLineParser`** *(needs P0)*
- New files: `src/command_line_parser.h/.cpp`. `ParsedCommand parse(const std::vector<std::string_view>& args) const`.
- Merge the logic from `search_options.cpp` and `analysis_options.cpp` into one class. If the first argument is `analyze`, parse analysis options; otherwise parse collection with zero or one query.
- Reject: unknown options, a missing value, `--min-stars abc` or `-1`, `--top 0`, `--sort name`, repeated options, and two query arguments.
- **T1 and T2 tests** (the parser part).

**D2 – `RepositoryReporter`** *(leaf)*
- New files: `src/repository_reporter.h/.cpp`. The constructor takes `std::ostream&` and stores it as a reference member.
- Port `print_summary` and `print_rows` from `src/reporter.cpp`. Keep the output format in the README unchanged.
- Port `tests/reporter_test.cpp` to the new class.

**D3 – `CrawlerApplication`** *(needs C2, D1, D2, P0)*
- New files: `src/crawler_application.h/.cpp`, exactly as declared in design.md §2.7.
- `run()` is the **only** `try/catch`. It writes errors to `err_` and returns `1` for any failure (the old code returned 2 for bad arguments, but the design says 1).
- `select_strategy()` uses the static-instance code given in the design.md bonus section.
- The order of steps matters: in analysis mode, load, analyze, print the summary and rows, save, and only then print `Exported N repositories to <path>`.
- Test fakes go in `tests/fakes.h`: a `FakeSource` (fixed vector or throws, counts `load()` calls) and a `RecordingExporter` (stores what it received, can be set to throw).
- **T1(e), T2 (run part), T3, T4, T12, T13 (with a recording exporter) and T14(a) tests.** None of these touch the network or the disk.

---

## Integration (last, whoever finishes first)

Needs every tree merged.

1. Rewrite `src/main.cpp` as the composition root (design.md §2.7): construct the client, the parser and the codec *before* `CrawlerApplication`, then pass a factory lambda that captures them by reference.
2. Delete the old files and drop the `_v2` suffixes: `search_options.*`, the old parse functions in `analysis_options.*`, `data_loader.*`, `repository_parser.*`, `repository_store.*`, `repository_filter.*`, the old `repository_analyzer.*`, `reporter.*` and `json_exporter.*`, along with their old tests. Update `CMakeLists.txt`.
3. **T15:** a 100-repository collection run with a fake source and the real reporter and exporter. A second, failing run must leave the file unchanged.
4. **T16 and T17:** rewrite `tests/analysis_e2e_test.cpp` against the new binary. Running it twice must produce byte-identical output.
5. Update the README (the error exit code is now 1; remove the "until the teammate-owned API client..." line). Run `ctest` and record the output as evidence (design.md §3.1).

## Suggested assignment

| Owner | Work | Rough size |
| --- | --- | --- |
| Person 1 | Tree A | medium (A3 and A4 are short) |
| Person 2 | Tree B | medium (B4 is the hard part) |
| Person 3 | Tree C+D | largest (D3 is the hard part) |
| First one done | Integration | small |

If Tree C+D turns out too large, the one split that costs little waiting is to hand **C1+C2** to Person 1 or 2. C is small, so do it first; then D3 only waits on code that will already be finished.
