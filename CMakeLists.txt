cmake_minimum_required(VERSION 3.20)

project(github_crawler VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(JSON_Install OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.66.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(httplib)

function(enable_crawler_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()
endfunction()

add_library(crawler_core STATIC
    src/command_line_parser.cpp
    src/crawler_application.cpp
    src/github_client.cpp
    src/github_repository_source.cpp
    src/github_response_parser.cpp
    src/json_repository_exporter.cpp
    src/json_repository_source.cpp
    src/repository_analyzer.cpp
    src/repository_json_codec.cpp
    src/repository_reporter.cpp
    src/sort_strategy.cpp
)
target_compile_features(crawler_core PUBLIC cxx_std_20)
target_include_directories(crawler_core PUBLIC src)
target_link_libraries(crawler_core PUBLIC
    httplib::httplib
    nlohmann_json::nlohmann_json
)
enable_crawler_warnings(crawler_core)

add_executable(github_project_crawler src/main.cpp)
target_compile_features(github_project_crawler PRIVATE cxx_std_20)
target_link_libraries(github_project_crawler PRIVATE crawler_core)
enable_crawler_warnings(github_project_crawler)

include(CTest)

if(BUILD_TESTING)
    function(add_crawler_test name source)
        add_executable(${name}_tests ${source})
        target_compile_features(${name}_tests PRIVATE cxx_std_20)
        target_link_libraries(${name}_tests PRIVATE crawler_core)
        enable_crawler_warnings(${name}_tests)
        add_test(NAME ${name} COMMAND ${name}_tests)
    endfunction()

    add_crawler_test(github_request tests/github_request_test.cpp)

    add_crawler_test(github_response_parser tests/github_response_parser_test.cpp)
    target_compile_definitions(github_response_parser_tests PRIVATE
        TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )

    add_crawler_test(repository_json_codec tests/repository_json_codec_test.cpp)
    target_compile_definitions(repository_json_codec_tests PRIVATE
        TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )

    add_crawler_test(json_repository_source tests/json_repository_source_test.cpp)
    target_compile_definitions(json_repository_source_tests PRIVATE
        TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )

    add_crawler_test(json_repository_exporter tests/json_repository_exporter_test.cpp)
    add_crawler_test(sort_strategy tests/sort_strategy_test.cpp)
    add_crawler_test(repository_analyzer tests/repository_analyzer_test.cpp)
    add_crawler_test(command_line_parser tests/command_line_parser_test.cpp)
    add_crawler_test(repository_reporter tests/repository_reporter_test.cpp)

    add_crawler_test(crawler_application tests/crawler_application_test.cpp)
    target_compile_definitions(crawler_application_tests PRIVATE
        TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )

    add_crawler_test(analysis_e2e tests/analysis_e2e_test.cpp)
    target_compile_definitions(analysis_e2e_tests PRIVATE
        CRAWLER_EXE="$<TARGET_FILE:github_project_crawler>"
        TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    add_dependencies(analysis_e2e_tests github_project_crawler)
endif()
