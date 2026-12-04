cmake_minimum_required(VERSION 3.20)

project(github_crawler VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
#a built in cmake module similar to include
include(FetchContent)

set(JSON_Install OFF CACHE BOOL "" FORCE)
set(JSON_Buildtests OFF CACHE BOOL "" FORCE)

# register a dependancy: a name we're choosing (nlohmann_json),
# where to get it (GIT_REPOSITORY), and the version (v3.12.0).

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

add_executable(github_project_crawler
    src/main.cpp
    src/analysis_options.cpp
    src/data_loader.cpp
    src/repository_filter.cpp
    src/search_options.cpp
    src/github_client.cpp
    src/repository_parser.cpp
    src/repository_store.cpp
    src/repository_analyzer.cpp
    src/reporter.cpp
    src/json_exporter.cpp

)

target_compile_features(github_project_crawler PRIVATE cxx_std_20)
target_include_directories(github_project_crawler PRIVATE src)
target_link_libraries(github_project_crawler PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(github_project_crawler PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

include(CTest)

if(BUILD_TESTING)
    function(add_crawler_test name)
        add_executable(${name}_tests ${ARGN})
        target_compile_features(${name}_tests PRIVATE cxx_std_20)
        target_include_directories(${name}_tests PRIVATE src)
        target_link_libraries(${name}_tests PRIVATE
                nlohmann_json::nlohmann_json
        )

        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${name}_tests PRIVATE
                    -Wall
                    -Wextra
                    -Wpedantic
            )
        endif()

        add_test(NAME ${name} COMMAND ${name}_tests)
    endfunction()

    add_executable(search_options_tests
            tests/search_options_test.cpp
            src/search_options.cpp
    )
    target_compile_features(search_options_tests PRIVATE cxx_std_20)
    target_include_directories(search_options_tests PRIVATE src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(search_options_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME search_options COMMAND search_options_tests)

    add_executable(repository_analyzer_tests
            tests/repository_analyzer_test.cpp
            src/repository_analyzer.cpp
    )
    target_compile_features(repository_analyzer_tests PRIVATE cxx_std_20)
    target_include_directories(repository_analyzer_tests PRIVATE src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(repository_analyzer_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME repository_analyzer COMMAND repository_analyzer_tests)

    add_executable(analysis_options_tests
            tests/analysis_options_test.cpp
            src/analysis_options.cpp
    )
    target_compile_features(analysis_options_tests PRIVATE cxx_std_20)
    target_include_directories(analysis_options_tests PRIVATE src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(analysis_options_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME analysis_options COMMAND analysis_options_tests)

    add_executable(data_loader_tests
            tests/data_loader_test.cpp
            src/data_loader.cpp
    )
    target_compile_features(data_loader_tests PRIVATE cxx_std_20)
    target_include_directories(data_loader_tests PRIVATE src)
    target_compile_definitions(data_loader_tests PRIVATE
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    target_link_libraries(data_loader_tests PRIVATE
            nlohmann_json::nlohmann_json
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(data_loader_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME data_loader COMMAND data_loader_tests)

    add_executable(repository_filter_tests
            tests/repository_filter_test.cpp
            src/repository_filter.cpp
    )
    target_compile_features(repository_filter_tests PRIVATE cxx_std_20)
    target_include_directories(repository_filter_tests PRIVATE src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(repository_filter_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME repository_filter COMMAND repository_filter_tests)
    add_executable(reporter_tests
            tests/reporter_test.cpp
            src/reporter.cpp
    )
    target_compile_features(reporter_tests PRIVATE cxx_std_20)
    target_include_directories(reporter_tests PRIVATE src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(reporter_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME reporter COMMAND reporter_tests)

    add_executable(json_exporter_tests
            tests/json_exporter_test.cpp
            src/json_exporter.cpp
    )
    target_compile_features(json_exporter_tests PRIVATE cxx_std_20)
    target_include_directories(json_exporter_tests PRIVATE src)
    target_link_libraries(json_exporter_tests PRIVATE
            nlohmann_json::nlohmann_json
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(json_exporter_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME json_exporter COMMAND json_exporter_tests)


    add_executable(analysis_integration_tests
            tests/analysis_int_test.cpp
            src/reporter.cpp
            src/json_exporter.cpp
            src/repository_filter.cpp
            src/repository_analyzer.cpp
    )
    target_compile_features(analysis_integration_tests PRIVATE cxx_std_20)
    target_include_directories(analysis_integration_tests PRIVATE src)
    target_link_libraries(analysis_integration_tests PRIVATE
            nlohmann_json::nlohmann_json
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(analysis_integration_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME analysis_integration COMMAND analysis_integration_tests)


    add_executable(analysis_e2e_tests
            tests/analysis_e2e_test.cpp
    )
    target_compile_features(analysis_e2e_tests PRIVATE cxx_std_20)
    target_compile_definitions(analysis_e2e_tests PRIVATE
            CRAWLER_EXE="$<TARGET_FILE:github_project_crawler>"
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    target_link_libraries(analysis_e2e_tests PRIVATE
            nlohmann_json::nlohmann_json
    )
    add_dependencies(analysis_e2e_tests github_project_crawler)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(analysis_e2e_tests PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_test(NAME analysis_e2e COMMAND analysis_e2e_tests)

    # --- Tree A ---
    add_library(crawler_tree_a STATIC
            src/github_client_v2.cpp
            src/github_response_parser.cpp
            src/github_repository_source.cpp
    )
    target_compile_features(crawler_tree_a PUBLIC cxx_std_20)
    target_include_directories(crawler_tree_a PUBLIC src)
    target_link_libraries(crawler_tree_a PUBLIC
            httplib::httplib
            nlohmann_json::nlohmann_json
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(crawler_tree_a PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_crawler_test(github_request
            tests/github_request_test.cpp
    )
    target_link_libraries(github_request_tests PRIVATE crawler_tree_a)

    add_crawler_test(github_response_parser
            tests/github_response_parser_test.cpp
    )
    target_compile_definitions(github_response_parser_tests PRIVATE
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    target_link_libraries(github_response_parser_tests PRIVATE crawler_tree_a)

    # --- Tree B ---
    add_crawler_test(repository_json_codec
            tests/repository_json_codec_test.cpp
            src/repository_json_codec.cpp
    )
    target_compile_definitions(repository_json_codec_tests PRIVATE
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    add_crawler_test(json_repository_source
            tests/json_repository_source_test.cpp
            src/json_repository_source.cpp
            src/repository_json_codec.cpp
    )
    target_compile_definitions(json_repository_source_tests PRIVATE
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    add_crawler_test(json_repository_exporter
            tests/json_repository_exporter_test.cpp
            src/json_repository_exporter.cpp
            src/repository_json_codec.cpp
    )


    # --- Tree C+D ---
    add_library(crawler_tree_cd STATIC
            src/sort_strategy.cpp
            src/repository_analyzer_v2.cpp
            src/command_line_parser.cpp
            src/repository_reporter.cpp
            src/crawler_application.cpp
    )
    target_compile_features(crawler_tree_cd PUBLIC cxx_std_20)
    target_include_directories(crawler_tree_cd PUBLIC src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(crawler_tree_cd PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()

    add_crawler_test(sort_strategy tests/sort_strategy_test.cpp)
    target_link_libraries(sort_strategy_tests PRIVATE crawler_tree_cd)

    add_crawler_test(repository_analyzer_v2 tests/repository_analyzer_v2_test.cpp)
    target_link_libraries(repository_analyzer_v2_tests PRIVATE crawler_tree_cd)

    add_crawler_test(command_line_parser tests/command_line_parser_test.cpp)
    target_link_libraries(command_line_parser_tests PRIVATE crawler_tree_cd)

    add_crawler_test(repository_reporter tests/repository_reporter_test.cpp)
    target_link_libraries(repository_reporter_tests PRIVATE crawler_tree_cd)

    add_crawler_test(crawler_application
            tests/crawler_application_test.cpp
            src/repository_json_codec.cpp
            src/json_repository_exporter.cpp
    )
    target_link_libraries(crawler_application_tests PRIVATE crawler_tree_cd)
    target_compile_definitions(crawler_application_tests PRIVATE
            TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    # --- Integration ---
endif()
