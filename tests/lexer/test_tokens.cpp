#include <string>

#include "niyu/lexer/token.hpp"
#include "test_helpers.hpp"

using namespace niyu;

namespace {

constexpr int kCount = static_cast<int>(TokenType::Count);
constexpr int kFirstKw = static_cast<int>(TokenType::KwLet);
constexpr int kLastKw = static_cast<int>(TokenType::KwVoid);
constexpr int kFirstFixed = kFirstKw;
constexpr int kLastFixed = static_cast<int>(TokenType::Dot);
constexpr int kFirstDynamic = static_cast<int>(TokenType::Identifier);
constexpr int kLastDynamic = static_cast<int>(TokenType::Error);

TokenType at(int i) { return static_cast<TokenType>(i); }

void to_string_matches_enumerators() {
    CHECK(std::string(to_string(TokenType::KwLet)) == "KwLet");
    CHECK(std::string(to_string(TokenType::KwVoid)) == "KwVoid");
    CHECK(std::string(to_string(TokenType::Arrow)) == "Arrow");
    CHECK(std::string(to_string(TokenType::Semicolon)) == "Semicolon");
    CHECK(std::string(to_string(TokenType::Dot)) == "Dot");
    CHECK(std::string(to_string(TokenType::Identifier)) == "Identifier");
    CHECK(std::string(to_string(TokenType::CharLiteral)) == "CharLiteral");
    CHECK(std::string(to_string(TokenType::EndOfFile)) == "EndOfFile");
    CHECK(std::string(to_string(TokenType::Error)) == "Error");
    for (int i = 0; i < kCount; ++i) {
        CHECK(std::string(to_string(at(i))) != "Unknown");
    }
    CHECK(std::string(to_string(TokenType::Count)) == "Unknown");
}

void token_text_table_is_in_enum_order() {
    CHECK(token_text(TokenType::KwLet) == "let");
    CHECK(token_text(TokenType::KwVoid) == "void");
    CHECK(token_text(TokenType::Plus) == "+");
    CHECK(token_text(TokenType::Percent) == "%");
    CHECK(token_text(TokenType::EqualEqual) == "==");
    CHECK(token_text(TokenType::GreaterEqual) == ">=");
    CHECK(token_text(TokenType::AmpAmp) == "&&");
    CHECK(token_text(TokenType::PercentAssign) == "%=");
    CHECK(token_text(TokenType::Arrow) == "->");
    CHECK(token_text(TokenType::LParen) == "(");
    CHECK(token_text(TokenType::Dot) == ".");
    for (int i = kFirstFixed; i <= kLastFixed; ++i) {
        CHECK(!token_text(at(i)).empty());
    }
    for (int i = kFirstDynamic; i <= kLastDynamic; ++i) {
        CHECK(token_text(at(i)).empty());
    }
    CHECK(token_text(TokenType::Count).empty());
}

void keyword_lookup_finds_every_keyword() {
    for (int i = kFirstKw; i <= kLastKw; ++i) {
        const auto found = keyword_lookup(token_text(at(i)));
        CHECK(found.has_value());
        if (found) CHECK(*found == at(i));
        CHECK(is_keyword(at(i)));
    }
}

void keyword_lookup_rejects_non_keywords() {
    CHECK(!keyword_lookup("letter").has_value());
    CHECK(!keyword_lookup("Let").has_value());
    CHECK(!keyword_lookup("").has_value());
    CHECK(!keyword_lookup("+").has_value());
    CHECK(!is_keyword(TokenType::Plus));
    CHECK(!is_keyword(TokenType::Identifier));
    CHECK(!is_keyword(TokenType::EndOfFile));
}

void default_token_is_eof() {
    const Token t;
    CHECK(t.is_eof());
    CHECK(t.lexeme.empty());
    CHECK(t.location.line == 1);
    CHECK(t.location.column == 1);
}

void token_accessors_and_formatting() {
    const Token t(TokenType::Identifier, "x", SourceLocation{3, 5});
    CHECK(t.is(TokenType::Identifier));
    CHECK(!t.is(TokenType::IntLiteral));
    CHECK(!t.is_eof());
    CHECK(!t.is_error());
    CHECK(t.to_string() == "Identifier('x') @3:5");

    const Token e(TokenType::Error, "@", SourceLocation{1, 2});
    CHECK(e.is_error());
}

void token_equality() {
    const Token a(TokenType::IntLiteral, "42", SourceLocation{1, 1});
    const Token b(TokenType::IntLiteral, "42", SourceLocation{1, 1});
    const Token c(TokenType::IntLiteral, "43", SourceLocation{1, 1});
    const Token d(TokenType::IntLiteral, "42", SourceLocation{2, 1});
    CHECK(a == b);
    CHECK(a != c);
    CHECK(a != d);
}

}  // namespace

int main() {
    return run_all({
        {"to_string_matches_enumerators", to_string_matches_enumerators},
        {"token_text_table_is_in_enum_order", token_text_table_is_in_enum_order},
        {"keyword_lookup_finds_every_keyword", keyword_lookup_finds_every_keyword},
        {"keyword_lookup_rejects_non_keywords", keyword_lookup_rejects_non_keywords},
        {"default_token_is_eof", default_token_is_eof},
        {"token_accessors_and_formatting", token_accessors_and_formatting},
        {"token_equality", token_equality},
    });
}
