#pragma once

// Tiny shared test helpers for the Tree C+D tests. Same expect() style as the
// older tests, plus a runner that turns an escaping exception into a failure
// (so a "not implemented" stub fails one test instead of crashing the suite).

#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "repository.h"

namespace test_support {

inline int failures = 0;

inline void expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

inline bool contains(const std::string& text, std::string_view part)
{
    return text.find(part) != std::string::npos;
}

// "owner/name" for each repository, in order.
inline std::vector<std::string> names(const std::vector<Repository>& repositories)
{
    std::vector<std::string> result;
    result.reserve(repositories.size());
    for (const Repository& repository : repositories) {
        result.push_back(repository.owner + "/" + repository.name);
    }
    return result;
}

inline std::string join(const std::vector<std::string>& parts)
{
    std::string result = "[";
    for (std::size_t index = 0; index < parts.size(); ++index) {
        if (index != 0) {
            result += ", ";
        }
        result += parts[index];
    }
    return result + "]";
}

// Checks exact owner/name order and prints both lists when they differ.
inline void expect_names(
    const std::vector<Repository>& actual,
    const std::vector<std::string>& expected,
    std::string_view message)
{
    const std::vector<std::string> actual_names = names(actual);
    if (actual_names != expected) {
        std::cerr << "FAIL: " << message << "\n"
                  << "      expected " << join(expected) << "\n"
                  << "      actual   " << join(actual_names) << '\n';
        ++failures;
    }
}

// Checks that each part appears in text, in the given order.
inline void expect_in_order(
    const std::string& text,
    const std::vector<std::string>& parts,
    std::string_view message)
{
    std::size_t position = 0;
    for (const std::string& part : parts) {
        const std::size_t found = text.find(part, position);
        if (found == std::string::npos) {
            std::cerr << "FAIL: " << message << " (missing or out of order: " << part << ")\n";
            ++failures;
            return;
        }
        position = found + part.size();
    }
}

// Passes when fn throws Exception and its message contains must_contain.
template <typename Exception, typename Function>
void expect_throws(Function&& fn, std::string_view must_contain, std::string_view message)
{
    try {
        fn();
    } catch (const Exception& error) {
        if (!contains(error.what(), must_contain)) {
            std::cerr << "FAIL: " << message << " (message \"" << error.what()
                      << "\" should mention \"" << must_contain << "\")\n";
            ++failures;
        }
        return;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << message << " (threw the wrong exception type: "
                  << error.what() << ")\n";
        ++failures;
        return;
    }
    std::cerr << "FAIL: " << message << " (nothing was thrown)\n";
    ++failures;
}

inline void run_test(std::string_view name, const std::function<void()>& test)
{
    try {
        test();
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << name << " threw: " << error.what() << '\n';
        ++failures;
    }
}

inline int finish(std::string_view suite)
{
    if (failures != 0) {
        std::cerr << failures << " " << suite << " check(s) failed\n";
        return 1;
    }
    std::cout << "All " << suite << " tests passed\n";
    return 0;
}

} // namespace test_support
