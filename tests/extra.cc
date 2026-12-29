#include "catch.hpp"
#include "jsonh/jsonh.h"

using namespace jsonh;

TEST_CASE("C-style comments are optional whitespace", "[extra]")
{
    const std::string input = "/* header\n */{/**/\"key\"/* : */: [1, /*\n2*/ \"/* text */\"]}/*tail*/";
    CHECK_FALSE(Parse(input, parse_flags::Json));
    auto parsed = Parse(input, parse_flags::IgnoreComments);
    REQUIRE(parsed);
    CHECK(Print(parsed.value.get(), print_flags::Json, Compact) == R"({"key":[1,"/* text */"]})");

    CHECK(Parse("/**//**/[/* a*b / */]// trailing", parse_flags::IgnoreComments));
    CHECK(Parse("// /* ignored\n[1/* // ignored */]", parse_flags::IgnoreComments));
    CHECK_FALSE(Parse("[] /* unfinished", parse_flags::IgnoreComments));
    CHECK_FALSE(Parse("[/* unfinished]", parse_flags::IgnoreComments));
    CHECK_FALSE(Parse("/*/[]", parse_flags::IgnoreComments));
    CHECK_FALSE(Parse("[]/", parse_flags::IgnoreComments));
}

TEST_CASE("block comments preserve error locations", "[extra]")
{
    auto parsed = Parse("/* a\nb */\n?", parse_flags::IgnoreComments);
    REQUIRE_FALSE(parsed.errors.empty());
    CHECK(parsed.errors.front().location.line == 3);
    CHECK(parsed.errors.front().location.column == 0);
}

// tests based on http://json.org/JSON_checker/
// If the JSON_checker is working correctly, it must accept all of the pass*.json files and reject all of the fail*.json files.

TEST_CASE("extra-commas", "[extra]")
{
    auto j = Parse(R"(
        {
            "hello": "world"
            "world": "hello"
            "array": [1 2 3 4 5]
            "empty": []
        }
    )",
                   parse_flags::IgnoreAllCommas);
    CHECK(j);
    CHECK(j.errors.empty());

    CHECK(Print(j.value.get(), print_flags::SkipCommas, Compact) ==
          "{\"array\":[1 2 3 4 5]\"empty\":[]\"hello\":\"world\"\"world\":\"hello\"}");

    CHECK(Print(j.value.get(), print_flags::SkipCommas, Pretty) ==
          "{\n"
          "  \"array\": [\n"
          "    1\n"
          "    2\n"
          "    3\n"
          "    4\n"
          "    5\n"
          "  ]\n"
          "  \"empty\": [\n"
          "  ]\n"
          "  \"hello\": \"world\"\n"
          "  \"world\": \"hello\"\n"
          "}\n");
}

TEST_CASE("extra-id-as-string", "[extra]")
{
    auto j = Parse(R"(
        {
            hello: world42,
            world_dog: hello-world
        }
    )",
                   parse_flags::IdentifierAsString);
    CHECK(j);
    CHECK(j.errors.empty());

    CHECK(Print(j.value.get(), print_flags::StringAsIdent, Compact) ==
          "{hello:world42,world_dog:hello-world}");

    CHECK(Print(j.value.get(), print_flags::StringAsIdent, Pretty) ==
          "{\n"
          "  hello: world42,\n"
          "  world_dog: hello-world\n"
          "}\n");
}
