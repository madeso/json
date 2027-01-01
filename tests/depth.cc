#include "catch.hpp"
#include "jsonh/jsonh.h"

#include <sstream>

using namespace jsonh;

namespace
{
    std::string NestedArrays(tloc depth)
    {
        return std::string(depth, '[') + "1" + std::string(depth, ']');
    }

    std::string NestedObjects(tloc depth)
    {
        std::string s;
        for (tloc i = 0; i < depth; i += 1)
        {
            s += "{\"a\":";
        }
        s += "1";
        for (tloc i = 0; i < depth; i += 1)
        {
            s += "}";
        }
        return s;
    }
}

TEST_CASE("depth-array-at-limit", "[depth]")
{
    auto j = Parse("[[[1]]]", parse_flags::Json, ParseOptions{3});
    REQUIRE(j);
    CHECK(j.errors.empty());
    REQUIRE(j.value != nullptr);
    CHECK(Print(j.value.get(), print_flags::Json, Compact) == "[[[1]]]");
}

TEST_CASE("depth-array-over-limit", "[depth]")
{
    auto j = Parse("[[[[1]]]]", parse_flags::Json, ParseOptions{3});
    REQUIRE_FALSE(j);
    CHECK(j.value == nullptr);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].message == "Maximum nesting depth of 3 exceeded");
    // the error points at the 4th '[' that couldn't be parsed
    CHECK(j.errors[0].location.line == 1);
    CHECK(j.errors[0].location.column == 3);

    std::ostringstream ss;
    ss << j.errors[0];
    CHECK(ss.str() == "MaxDepthExceeded(1, 3): Maximum nesting depth of 3 exceeded");
}

TEST_CASE("depth-object-at-limit", "[depth]")
{
    auto j = Parse(R"({"a":{"b":{"c":1}}})", parse_flags::Json, ParseOptions{3});
    REQUIRE(j);
    CHECK(j.errors.empty());
    REQUIRE(j.value != nullptr);
    CHECK(Print(j.value.get(), print_flags::Json, Compact) == R"({"a":{"b":{"c":1}}})");
}

TEST_CASE("depth-object-over-limit", "[depth]")
{
    auto j = Parse(R"({"a":{"b":{"c":{"d":1}}}})", parse_flags::Json, ParseOptions{3});
    REQUIRE_FALSE(j);
    CHECK(j.value == nullptr);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].message == "Maximum nesting depth of 3 exceeded");
    // the error points at the 4th '{' that couldn't be parsed
    CHECK(j.errors[0].location.line == 1);
    CHECK(j.errors[0].location.column == 15);
}

TEST_CASE("depth-mixed-nesting", "[depth]")
{
    const std::string src = R"([{"a":[{"b":1}]}])";

    auto at_limit = Parse(src, parse_flags::Json, ParseOptions{4});
    REQUIRE(at_limit);
    CHECK(at_limit.errors.empty());

    auto over_limit = Parse(src, parse_flags::Json, ParseOptions{3});
    REQUIRE_FALSE(over_limit);
    REQUIRE(over_limit.errors.size() == 1);
    CHECK(over_limit.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(over_limit.errors[0].message == "Maximum nesting depth of 3 exceeded");
    // the error points at the '{' of {"b":1} that couldn't be parsed
    CHECK(over_limit.errors[0].location.line == 1);
    CHECK(over_limit.errors[0].location.column == 7);
}

TEST_CASE("depth-limit-one", "[depth]")
{
    CHECK(Parse("[1]", parse_flags::Json, ParseOptions{1}));
    CHECK(Parse("[]", parse_flags::Json, ParseOptions{1}));
    CHECK(Parse("{}", parse_flags::Json, ParseOptions{1}));
    CHECK(Parse(R"({"a":1})", parse_flags::Json, ParseOptions{1}));

    auto nested_array = Parse("[[]]", parse_flags::Json, ParseOptions{1});
    REQUIRE_FALSE(nested_array);
    REQUIRE(nested_array.errors.size() == 1);
    CHECK(nested_array.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(nested_array.errors[0].location.column == 1);

    auto nested_object = Parse(R"({"a":{}})", parse_flags::Json, ParseOptions{1});
    REQUIRE_FALSE(nested_object);
    REQUIRE(nested_object.errors.size() == 1);
    CHECK(nested_object.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(nested_object.errors[0].location.column == 5);

    auto array_with_object = Parse(R"([{"a":1}])", parse_flags::Json, ParseOptions{1});
    REQUIRE_FALSE(array_with_object);
    REQUIRE(array_with_object.errors.size() == 1);
    CHECK(array_with_object.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(array_with_object.errors[0].location.column == 1);
}

TEST_CASE("depth-limit-zero", "[depth]")
{
    // the root array or object has depth 1 so a max_depth of 0 accepts nothing
    auto j = Parse("[]", parse_flags::Json, ParseOptions{0});
    REQUIRE_FALSE(j);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].message == "Maximum nesting depth of 0 exceeded");
    CHECK(j.errors[0].location.line == 1);
    CHECK(j.errors[0].location.column == 0);
}

TEST_CASE("depth-can-be-lowered", "[depth]")
{
    const auto options = ParseOptions{50};

    REQUIRE(Parse(NestedArrays(50), parse_flags::Json, options));
    REQUIRE(Parse(NestedObjects(50), parse_flags::Json, options));

    auto arrays = Parse(NestedArrays(51), parse_flags::Json, options);
    REQUIRE_FALSE(arrays);
    REQUIRE(arrays.errors.size() == 1);
    CHECK(arrays.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(arrays.errors[0].message == "Maximum nesting depth of 50 exceeded");
    CHECK(arrays.errors[0].location.column == 50);

    auto objects = Parse(NestedObjects(51), parse_flags::Json, options);
    REQUIRE_FALSE(objects);
    REQUIRE(objects.errors.size() == 1);
    CHECK(objects.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(objects.errors[0].message == "Maximum nesting depth of 50 exceeded");
}

TEST_CASE("depth-can-be-raised", "[depth]")
{
    // 1100 levels is deeper than the default limit of 1024
    const auto options = ParseOptions{1100};

    REQUIRE(Parse(NestedArrays(1100), parse_flags::Json, options));
    REQUIRE(Parse(NestedObjects(1100), parse_flags::Json, options));

    auto j = Parse(NestedArrays(1101), parse_flags::Json, options);
    REQUIRE_FALSE(j);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].message == "Maximum nesting depth of 1100 exceeded");
    CHECK(j.errors[0].location.column == 1100);
}

TEST_CASE("depth-default-is-optional", "[depth]")
{
    CHECK(ParseOptions::DefaultMaxDepth == 1024);

    const std::string src = NestedArrays(10);
    CHECK(Parse(src, parse_flags::Json));
    CHECK(Parse(src, parse_flags::Json, ParseOptions{}));
    CHECK(Parse(src, parse_flags::Json, ParseOptions{ParseOptions::DefaultMaxDepth}));

    const auto explicit_default = Parse(src, parse_flags::Json, ParseOptions{ParseOptions::DefaultMaxDepth});
    REQUIRE(explicit_default);
    CHECK(explicit_default.errors.empty());
}

TEST_CASE("depth-default-parses-1000-levels", "[depth]")
{
    // 1000 levels deep is the deepest input that was known to parse without a
    // problem before the limit existed, so it still parses by default
    auto arrays = Parse(NestedArrays(1000), parse_flags::Json);
    REQUIRE(arrays);
    CHECK(arrays.errors.empty());

    auto objects = Parse(NestedObjects(1000), parse_flags::Json);
    REQUIRE(objects);
    CHECK(objects.errors.empty());
}

TEST_CASE("depth-default-at-limit", "[depth]")
{
    const tloc limit = ParseOptions::DefaultMaxDepth;

    auto arrays = Parse(NestedArrays(limit), parse_flags::Json);
    REQUIRE(arrays);
    CHECK(arrays.errors.empty());

    auto objects = Parse(NestedObjects(limit), parse_flags::Json);
    REQUIRE(objects);
    CHECK(objects.errors.empty());
}

TEST_CASE("depth-default-over-limit", "[depth]")
{
    const tloc limit = ParseOptions::DefaultMaxDepth;

    auto arrays = Parse(NestedArrays(limit + 1), parse_flags::Json);
    REQUIRE_FALSE(arrays);
    REQUIRE(arrays.errors.size() == 1);
    CHECK(arrays.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(arrays.errors[0].message == "Maximum nesting depth of 1024 exceeded");
    CHECK(arrays.errors[0].location.line == 1);
    CHECK(arrays.errors[0].location.column == limit);

    auto objects = Parse(NestedObjects(limit + 1), parse_flags::Json);
    REQUIRE_FALSE(objects);
    REQUIRE(objects.errors.size() == 1);
    CHECK(objects.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(objects.errors[0].message == "Maximum nesting depth of 1024 exceeded");
    CHECK(objects.errors[0].location.line == 1);
}

TEST_CASE("depth-default-rejects-pathological-nesting", "[depth]")
{
    // 1000000 levels deep used to overflow the stack (see data/reallydeep1m.json)
    const std::string src = std::string(1000000, '[') + std::string(1000000, ']');

    auto j = Parse(src, parse_flags::Json);
    REQUIRE_FALSE(j);
    CHECK(j.value == nullptr);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(j.errors[0].message == "Maximum nesting depth of 1024 exceeded");
    CHECK(j.errors[0].location.line == 1);
    CHECK(j.errors[0].location.column == ParseOptions::DefaultMaxDepth);
}

TEST_CASE("depth-works-with-other-flags", "[depth]")
{
    const std::string src = R"(
        {
            // a comment
            a: { b: [1 2 { c: 3 }] }
        }
    )";
    const auto flags = static_cast<parse_flags::Type>(
        parse_flags::IgnoreComments | parse_flags::IgnoreAllCommas | parse_flags::IdentifierAsString);

    // {"a": ...} is 1, its value object is 2, the [..] array is 3 and {c:3} is 4
    auto at_limit = Parse(src, flags, ParseOptions{4});
    REQUIRE(at_limit);
    CHECK(at_limit.errors.empty());

    auto over_limit = Parse(src, flags, ParseOptions{3});
    REQUIRE_FALSE(over_limit);
    REQUIRE(over_limit.errors.size() == 1);
    CHECK(over_limit.errors[0].type == ErrorType::MaxDepthExceeded);
    CHECK(over_limit.errors[0].message == "Maximum nesting depth of 3 exceeded");
}
