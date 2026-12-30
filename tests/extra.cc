#include "catch.hpp"
#include "jsonh/jsonh.h"

using namespace jsonh;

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

TEST_CASE("depth counts open containers only", "[extra][depth]")
{
    CHECK_FALSE(Parse("[]", parse_flags::Json, 0));
    CHECK_FALSE(Parse("{}", parse_flags::Json, 0));
    CHECK(Parse(R"([1, true, null, "[{"])", parse_flags::Json, 1));
    CHECK(Parse(R"({"a": [], "b": {"c": 1}})", parse_flags::Json, 2));
    CHECK(Parse(R"([{}, [], {}])", parse_flags::Json, 2));
    CHECK_FALSE(Parse(R"({"a": {"b": []}})", parse_flags::Json, 2));
}

TEST_CASE("depth error points to the first disallowed container", "[extra][depth]")
{
    auto j = Parse("[\n  {key: 1}]", parse_flags::IdentifierAsString, 1);
    REQUIRE_FALSE(j);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].location.line == 2);
    CHECK(j.errors[0].location.column == 2);

    std::ostringstream message;
    message << j;
    CHECK(message.str().find("MaxDepthExceeded") != std::string::npos);
}
