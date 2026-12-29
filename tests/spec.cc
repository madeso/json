#include "catch.hpp"
#include "jsonh/jsonh.h"

using namespace jsonh;

// this comes from the spec http://www.ecma-international.org/publications/files/ECMA-ST/ECMA-404.pdf

TEST_CASE("same-chars", "[spec]")
{
    auto j = Parse(R"(["\u002F", "\u002f", "\/", "/"])", parse_flags::Json);
    REQUIRE(j);
    REQUIRE(j.value->AsArray() != nullptr);
    const auto& array = j.value->AsArray()->array;
    REQUIRE(array.size() == 4);

    auto* a = array[0]->AsString();
    auto* b = array[1]->AsString();
    auto* c = array[2]->AsString();
    auto* d = array[3]->AsString();

    REQUIRE(a);
    REQUIRE(b);
    REQUIRE(c);
    REQUIRE(d);

    const std::string forward_slash = "/";
    CHECK(a->string == forward_slash);
    CHECK(b->string == forward_slash);
    CHECK(c->string == forward_slash);
    CHECK(d->string == forward_slash);
}

TEST_CASE("Root numbers retain their types and source locations", "[spec]")
{
    auto integer = Parse(" \r\n\t -42 \n", parse_flags::Json);
    REQUIRE(integer);
    REQUIRE(integer.value->AsInt());
    CHECK(integer.value->AsInt()->integer == -42);
    CHECK(integer.value->location.line == 2);
    CHECK(integer.value->location.column == 2);

    auto number = Parse("5.0", parse_flags::Json);
    REQUIRE(number);
    REQUIRE(number.value->AsNumber());
    CHECK(number.value->AsNumber()->number == 5.0);
}

TEST_CASE("Boolean and null roots", "[spec]")
{
    auto t = Parse("true", parse_flags::Json);
    REQUIRE(t);
    REQUIRE(t.value->AsBool());
    CHECK(t.value->AsBool()->boolean);

    auto f = Parse("false", parse_flags::Json);
    REQUIRE(f);
    REQUIRE(f.value->AsBool());
    CHECK_FALSE(f.value->AsBool()->boolean);

    auto n = Parse("null", parse_flags::Json);
    REQUIRE(n);
    CHECK(n.value->AsNull());
}

TEST_CASE("Missing or incomplete root values are rejected", "[spec]")
{
    const auto input = GENERATE("", " \t\r\n", "tru", "fals", "nul", "\"unfinished", "-", "1.", "1e+");
    CAPTURE(input);
    auto j = Parse(input, parse_flags::Json);
    REQUIRE_FALSE(j);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::InvalidCharacter);
}

TEST_CASE("Extra input after a root value is rejected", "[spec]")
{
    const auto input = GENERATE("1 2", "3.5x", "truefalse", "null!", R"("text" [])", "42 // comment");
    CAPTURE(input);
    auto j = Parse(input, parse_flags::Json);
    REQUIRE_FALSE(j);
    REQUIRE(j.errors.size() == 1);
    CHECK(j.errors[0].type == ErrorType::NotEof);
}

TEST_CASE("Root values respect parser flags", "[spec]")
{
    auto j = Parse("// before\n  42 // after\n", parse_flags::IgnoreComments);
    REQUIRE(j);
    REQUIRE(j.value->AsInt());
    CHECK(j.value->AsInt()->integer == 42);
    CHECK(j.value->location.line == 2);
    CHECK(j.value->location.column == 2);

    auto extra = Parse("42 // comment\n  true", parse_flags::IgnoreComments);
    REQUIRE_FALSE(extra);
    REQUIRE(extra.errors.size() == 1);
    CHECK(extra.errors[0].type == ErrorType::NotEof);
    CHECK(extra.errors[0].location.line == 2);
    CHECK(extra.errors[0].location.column == 2);

    CHECK_FALSE(Parse("hello-world", parse_flags::Json));
    auto id = Parse("hello-world", parse_flags::IdentifierAsString);
    REQUIRE(id);
    REQUIRE(id.value->AsString());
    CHECK(id.value->AsString()->string == "hello-world");
}
