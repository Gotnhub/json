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

#include <cstdio>
#include <fstream>

namespace
{
std::string create_temp_file(const std::string& content)
{
    static int counter = 0;
    std::string filename = "json_parse_file_test_" + std::to_string(counter++) + ".json";
    std::ofstream file(filename);
    file << content;
    file.close();
    return filename;
}

void remove_temp_file(const std::string& filename)
{
    std::remove(filename.c_str());
}

class TempFileGuard
{
  public:
    explicit TempFileGuard(const std::string& filename) : m_filename(filename) {}
    ~TempFileGuard()
    {
        remove_temp_file(m_filename);
    }
    const std::string& filename() const
    {
        return m_filename;
    }
  private:
    std::string m_filename;
};

TempFileGuard create_temp_file_guard(const std::string& content)
{
    return TempFileGuard(create_temp_file(content));
}
}

TEST_CASE("parse_file function")
{
    SECTION("basic valid JSON file")
    {
        auto guard = create_temp_file_guard(R"({"key": "value", "number": 42})");
        json j = json::parse_file(guard.filename());
        CHECK(j["key"] == "value");
        CHECK(j["number"] == 42);
    }

    SECTION("parse_file with comments - relaxed mode (default)")
    {
        auto guard = create_temp_file_guard(R"(
{
    // this is a line comment
    "name": "test",
    /* this is a block comment */
    "value": 123
}
)");
        json j = json::parse_file(guard.filename());
        CHECK(j["name"] == "test");
        CHECK(j["value"] == 123);
    }

    SECTION("parse_file with trailing commas - relaxed mode (default)")
    {
        auto guard = create_temp_file_guard(R"(
{
    "items": [
        "a",
        "b",
        "c",
    ],
    "count": 3,
}
)");
        json j = json::parse_file(guard.filename());
        CHECK(j["items"].size() == 3);
        CHECK(j["items"][0] == "a");
        CHECK(j["items"][1] == "b");
        CHECK(j["items"][2] == "c");
        CHECK(j["count"] == 3);
    }

    SECTION("parse_file with comments and trailing commas - relaxed mode (default)")
    {
        auto guard = create_temp_file_guard(R"(
{
    // configuration file
    "config": {
        "enabled": true, // enable feature
        "timeout": 30,   /* timeout in seconds */
    },
    /* list of servers */
    "servers": [
        "server1",
        "server2", // backup server
    ],
}
)");
        json j = json::parse_file(guard.filename());
        CHECK(j["config"]["enabled"] == true);
        CHECK(j["config"]["timeout"] == 30);
        CHECK(j["servers"].size() == 2);
    }

    SECTION("parse_file strict mode - comments not allowed")
    {
        auto guard = create_temp_file_guard(R"(
{
    // this comment should cause error in strict mode
    "key": "value"
}
)");
        CHECK_THROWS_AS(json::parse_file(guard.filename(), nullptr, true, false, false), json::parse_error&);
    }

    SECTION("parse_file strict mode - trailing commas not allowed")
    {
        auto guard = create_temp_file_guard(R"(
{
    "key": "value",
}
)");
        CHECK_THROWS_AS(json::parse_file(guard.filename(), nullptr, true, false, false), json::parse_error&);
    }

    SECTION("parse_file strict mode - both comments and trailing commas not allowed")
    {
        auto guard = create_temp_file_guard(R"(
{
    // comment
    "items": [1, 2, 3,],
}
)");
        CHECK_THROWS_AS(json::parse_file(guard.filename(), nullptr, true, false, false), json::parse_error&);
    }

    SECTION("parse_file non-existent file - error contains file path")
    {
        std::string non_existent_path = "/non/existent/path/to/file.json";
        try
        {
            json::parse_file(non_existent_path);
        }
        catch (const json::parse_error& e)
        {
            std::string msg = e.what();
            CHECK(msg.find(non_existent_path) != std::string::npos);
        }
    }

    SECTION("parse_file invalid JSON - error contains file path")
    {
        auto guard = create_temp_file_guard(R"(
{
    "invalid": missing_quotes
}
)");
        try
        {
            json::parse_file(guard.filename());
        }
        catch (const json::parse_error& e)
        {
            std::string msg = e.what();
            CHECK(msg.find(guard.filename()) != std::string::npos);
        }
    }

    SECTION("parse_file with parser callback")
    {
        auto guard = create_temp_file_guard(R"({"a": 1, "b": 2, "c": 3})");
        int callback_count = 0;
        json::parser_callback_t cb = [&callback_count](int, json::parse_event_t, json&)
        {
            callback_count++;
            return true;
        };
        json j = json::parse_file(guard.filename(), cb);
        CHECK(callback_count > 0);
        CHECK(j["a"] == 1);
    }

    SECTION("parse_file with allow_exceptions = false")
    {
        auto guard = create_temp_file_guard(R"(invalid json)");
        json j = json::parse_file(guard.filename(), nullptr, false);
        CHECK(j.is_discarded());
    }

    SECTION("parse_file empty file")
    {
        auto guard = create_temp_file_guard("");
        CHECK_THROWS_AS(json::parse_file(guard.filename()), json::parse_error&);
    }

    SECTION("parse_file array with comments and trailing comma")
    {
        auto guard = create_temp_file_guard(R"(
[
    // first item
    1,
    2, // second item
    3, /* third item */
]
)");
        json j = json::parse_file(guard.filename());
        CHECK(j.is_array());
        CHECK(j.size() == 3);
        CHECK(j[0] == 1);
        CHECK(j[1] == 2);
        CHECK(j[2] == 3);
    }

    SECTION("parse_file nested structures with comments and trailing commas")
    {
        auto guard = create_temp_file_guard(R"(
{
    "outer": {
        "inner": [
            {
                "x": 1,
            },
            {
                "y": 2, // comment
            },
        ],
    },
}
)");
        json j = json::parse_file(guard.filename());
        CHECK(j["outer"]["inner"].size() == 2);
        CHECK(j["outer"]["inner"][0]["x"] == 1);
        CHECK(j["outer"]["inner"][1]["y"] == 2);
    }

    SECTION("parse_file comparison with strict parse")
    {
        auto guard = create_temp_file_guard(R"(
{
    // comment
    "a": 1,
}
)");
        json j_relaxed = json::parse_file(guard.filename());
        CHECK(j_relaxed["a"] == 1);

        std::ifstream file(guard.filename());
        CHECK_THROWS_AS(json::parse(file), json::parse_error&);
    }
}
