//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++ (supporting code)
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

#include "doctest_compatibility.h"

#include <nlohmann/json.hpp>
using nlohmann::json;
#ifdef JSON_TEST_NO_GLOBAL_UDLS
    using namespace nlohmann::literals; // NOLINT(google-build-using-namespace)
#endif

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

namespace
{

// Helper function to create a temporary file with given content
std::string create_temp_file(const std::string& content)
{
    // Create a unique temporary file
    char filename[] = "/tmp/json_test_XXXXXX";
    int fd = mkstemp(filename);
    if (fd == -1)
    {
        return "";
    }

    std::ofstream ofs(filename);
    ofs << content;
    ofs.close();
    close(fd);

    return std::string(filename);
}

// Helper function to delete a temporary file
void delete_temp_file(const std::string& filename)
{
    std::remove(filename.c_str());
}

} // namespace

TEST_CASE("parse_file with relaxed parsing")
{
    SECTION("parse file with comments")
    {
        // Test with single-line comments
        {
            std::string json_with_comments = R"({
                // This is a comment
                "key": "value"
            })";
            std::string filename = create_temp_file(json_with_comments);
            REQUIRE(!filename.empty());

            // Relaxed parsing (default) should succeed
            json j = json::parse_file(filename);
            CHECK(j["key"] == "value");

            delete_temp_file(filename);
        }

        // Test with multi-line comments
        {
            std::string json_with_block_comments = R"({
                /* This is a
                   multi-line comment */
                "key": "value"
            })";
            std::string filename = create_temp_file(json_with_block_comments);
            REQUIRE(!filename.empty());

            // Relaxed parsing (default) should succeed
            json j = json::parse_file(filename);
            CHECK(j["key"] == "value");

            delete_temp_file(filename);
        }
    }

    SECTION("parse file with trailing commas")
    {
        // Test array with trailing comma
        {
            std::string json_with_trailing_comma = R"([1, 2, 3,])";
            std::string filename = create_temp_file(json_with_trailing_comma);
            REQUIRE(!filename.empty());

            // Relaxed parsing (default) should succeed
            json j = json::parse_file(filename);
            CHECK(j == json({1, 2, 3}));

            delete_temp_file(filename);
        }

        // Test object with trailing comma
        {
            std::string json_with_trailing_comma = R"({
                "a": 1,
                "b": 2,
            })";
            std::string filename = create_temp_file(json_with_trailing_comma);
            REQUIRE(!filename.empty());

            // Relaxed parsing (default) should succeed
            json j = json::parse_file(filename);
            CHECK(j["a"] == 1);
            CHECK(j["b"] == 2);

            delete_temp_file(filename);
        }
    }

    SECTION("parse file with both comments and trailing commas")
    {
        std::string json_relaxed = R"({
            // Configuration file
            "name": "test",
            "values": [1, 2, 3,],  // array with trailing comma
            "enabled": true,      // another comment
        })";
        std::string filename = create_temp_file(json_relaxed);
        REQUIRE(!filename.empty());

        // Relaxed parsing (default) should succeed
        json j = json::parse_file(filename);
        CHECK(j["name"] == "test");
        CHECK(j["values"] == json({1, 2, 3}));
        CHECK(j["enabled"] == true);

        delete_temp_file(filename);
    }
}

TEST_CASE("parse_file strict mode fails with relaxed input")
{
    SECTION("strict parsing fails with comments")
    {
        std::string json_with_comments = R"({
            // This is a comment
            "key": "value"
        })";
        std::string filename = create_temp_file(json_with_comments);
        REQUIRE(!filename.empty());

        // Strict parsing (ignore_comments=false) should fail
        CHECK_THROWS_AS(json::parse_file(filename, nullptr, true, false, false), json::exception);

        delete_temp_file(filename);
    }

    SECTION("strict parsing fails with trailing commas")
    {
        std::string json_with_trailing_comma = R"([1, 2, 3,])";
        std::string filename = create_temp_file(json_with_trailing_comma);
        REQUIRE(!filename.empty());

        // Strict parsing (ignore_trailing_commas=false) should fail
        CHECK_THROWS_AS(json::parse_file(filename, nullptr, true, false, false), json::exception);

        delete_temp_file(filename);
    }
}

TEST_CASE("parse_file error includes file path")
{
    SECTION("error message contains file path for invalid JSON")
    {
        std::string invalid_json = R"({"key": invalid_value})";
        std::string filename = create_temp_file(invalid_json);
        REQUIRE(!filename.empty());

        try
        {
            json j = json::parse_file(filename);
            CHECK(false); // Should not reach here
        }
        catch (const json::exception& e)
        {
            std::string what = e.what();
            // Error message should contain the file path
            CHECK(what.find(filename) != std::string::npos);
            // Error code should be 504 (parse error with file info)
            CHECK(e.id == 504);
        }

        delete_temp_file(filename);
    }

    SECTION("error message contains file path for non-existent file")
    {
        std::string non_existent_file = "/tmp/non_existent_json_file_12345.json";

        try
        {
            json j = json::parse_file(non_existent_file);
            CHECK(false); // Should not reach here
        }
        catch (const json::exception& e)
        {
            std::string what = e.what();
            // Error message should contain the file path
            CHECK(what.find(non_existent_file) != std::string::npos);
            // Error code should be 503 (file open error)
            CHECK(e.id == 503);
        }
    }
}

TEST_CASE("parse_file with valid JSON")
{
    SECTION("parse valid JSON file")
    {
        std::string valid_json = R"({
            "name": "test",
            "count": 42,
            "nested": {
                "key": "value"
            }
        })";
        std::string filename = create_temp_file(valid_json);
        REQUIRE(!filename.empty());

        json j = json::parse_file(filename);
        CHECK(j["name"] == "test");
        CHECK(j["count"] == 42);
        CHECK(j["nested"]["key"] == "value");

        delete_temp_file(filename);
    }
}
