#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace jsonh
{
    ///////////////////////////////////////////////////////////////////////////////////////////////
    //

    using tint = int64_t;
    using tnum = double;
    using tloc = std::size_t;

    ///////////////////////////////////////////////////////////////////////////////////////////////
    //

    enum class ErrorType
    {
        Note,
        InvalidCharacter,
        UnclosedArray,
        UnclosedObject,
        NotEof,
        InvalidNumber,
        IllegalEscape,
        InvalidCharacterInString,
        UnexpectedEof,
        DuplicateKey,
        MaxDepthExceeded,
        UnknownError
    };

    namespace parse_flags
    {
        enum Type
        {
            None = 0,

            /// if set duplicate keys are handled by ignoring all but the latest
            /// if not set, duplicate keys are considered an error
            DuplicateKeysOnlyLatest = 1 << 1,

            /// if set, all commas are optional
            IgnoreAllCommas = 1 << 2,

            /// if set, identifiers (including names with -) are considered strings
            IdentifierAsString = 1 << 3,

            /// Ignore c style comments
            IgnoreComments = 1 << 4,

            Json = None
        };
    }

    namespace print_flags
    {
        enum Type
        {
            None = 0,

            // don't write commas
            SkipCommas = 1 << 1,

            // if string is an "identifier", don't add quotes
            StringAsIdent = 1 << 2,

            Json = None
        };
    }

    ///////////////////////////////////////////////////////////////////////////////////////////////
    //

    struct Location
    {
        constexpr Location()
            : line(0)
            , column(0)
        {
        }

        constexpr Location(tloc l, tloc c)
            : line(l)
            , column(c)
        {
        }

        tloc line;
        tloc column;
    };

    struct Error
    {
        ErrorType type;
        std::string message;
        Location location;

        Error(ErrorType t, std::string m, const Location& l = Location{});
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    // actual JSON types

    struct Visitor;

    struct Value;
    struct Object;
    struct Array;
    struct String;
    struct Number;
    struct Int;
    struct Bool;
    struct Null;

    struct Value
    {
        Location location;

        // only exact matches
        virtual Object* AsObject();
        virtual Array* AsArray();
        virtual String* AsString();
        virtual Number* AsNumber();
        virtual Int* AsInt();
        virtual Bool* AsBool();
        virtual Null* AsNull();

        virtual void Visit(Visitor* visitor) = 0;
        virtual ~Value() = default;
    };

    struct Object : public Value
    {
        std::map<std::string, std::unique_ptr<Value>> object;

        void Visit(Visitor* visitor) override;
        Object* AsObject() override;
    };

    struct Array : public Value
    {
        std::vector<std::unique_ptr<Value>> array;

        void Visit(Visitor* visitor) override;
        Array* AsArray() override;
    };

    struct String : public Value
    {
        std::string string;

        void Visit(Visitor* visitor) override;
        String* AsString() override;
        explicit String(std::string s = "");
    };

    struct Number : public Value
    {
        tnum number;

        void Visit(Visitor* visitor) override;
        Number* AsNumber() override;
        explicit Number(tnum d);
    };

    struct Int : public Value
    {
        tint integer;

        void Visit(Visitor* visitor) override;
        Int* AsInt() override;
        explicit Int(tint i);
    };

    struct Bool : public Value
    {
        bool boolean;

        void Visit(Visitor* visitor) override;
        Bool* AsBool() override;
        explicit Bool(bool b);
    };

    struct Null : public Value
    {
        void Visit(Visitor* visitor) override;
        Null* AsNull() override;
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    // Parse/print types

    struct ParseResult
    {
        // contains errors if parsing failed
        std::vector<Error> errors;

        // is non-null if parsing succeeded
        std::unique_ptr<Value> value;

        [[nodiscard]] bool HasError() const;
        operator bool() const;
    };

    struct ParseOptions
    {
        /// The max_depth used when no options are given to Parse.
        ///
        /// 1024 is deep enough for any reasonable hand written json document
        /// (including the 1000 levels deep test files that parsed without a
        /// problem before the limit existed) while still being small enough
        /// to never exhaust the stack.
        static constexpr tloc DefaultMaxDepth = 1024;

        /// The maximum allowed nesting depth of arrays and objects.
        ///
        /// The root array or object has depth 1 and each nested array or
        /// object adds one level, so a max_depth of 3 accepts [[[1]]] but
        /// rejects [[[[1]]]]. A max_depth of 0 accepts no arrays or objects
        /// at all.
        ///
        /// Parsing something nested deeper than max_depth fails with an
        /// ErrorType::MaxDepthExceeded error instead of overflowing the stack.
        tloc max_depth = DefaultMaxDepth;
    };

    struct PrintStyle
    {
        std::string_view indent;
        std::string_view space;
        std::string_view newline;
    };

    constexpr PrintStyle Pretty = PrintStyle{"  ", " ", "\n"};
    constexpr PrintStyle Compact = PrintStyle{"", "", ""};

    ///////////////////////////////////////////////////////////////////////////////////////////////
    // Parse and print functions

    /// Parse using the given flags and the default ParseOptions.
    ParseResult Parse(const std::string& str, parse_flags::Type flags);

    /// Parse using the given flags and options.
    ///
    /// Example: Parse(text, parse_flags::Json, ParseOptions{64}) rejects
    /// arrays and objects nested deeper than 64 levels.
    ParseResult Parse(const std::string& str, parse_flags::Type flags, const ParseOptions& options);

    std::string Print(Value* value, print_flags::Type flags, const PrintStyle& pp);

    ///////////////////////////////////////////////////////////////////////////////////////////////
    //

    struct Visitor
    {
        virtual ~Visitor() = default;
        // will not recurse, if you want to visit the children, you have to keep calling Visit
        virtual void VisitObject(Object* object) = 0;
        virtual void VisitArray(Array* array) = 0;

        virtual void VisitString(String* string) = 0;
        virtual void VisitNumber(Number* number) = 0;
        virtual void VisitBool(Bool* boolean) = 0;
        virtual void VisitNull(Null* null) = 0;
        virtual void VisitInt(Int* integer) = 0;
    };

    ///////////////////////////////////////////////////////////////////////////////////////////////
    // streams

    std::ostream& operator<<(std::ostream& s, const ErrorType& type);
    std::ostream& operator<<(std::ostream& s, const Location& location);
    std::ostream& operator<<(std::ostream& s, const Error& error);
    std::ostream& operator<<(std::ostream& s, const ParseResult& result);
}
