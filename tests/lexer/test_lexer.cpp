#include <initializer_list>
#include <string>
#include <vector>

#include "niyu/lexer/lexer.hpp"
#include "test_helpers.hpp"

using namespace niyu;
using T = TokenType;

namespace {

const std::string NL(1, static_cast<char>(10));
const std::string CR(1, static_cast<char>(13));
const std::string TAB(1, static_cast<char>(9));
const std::string BS(1, static_cast<char>(92));

std::vector<Token> lex(const std::string& src) { return Lexer(src).tokenize(); }

// True if tokens match `expected` followed by exactly one EndOfFile.
bool same_types(const std::string& src, std::initializer_list<TokenType> expected) {
    const std::vector<Token> toks = lex(src);
    if (toks.size() != expected.size() + 1) return false;
    std::size_t i = 0;
    for (const TokenType t : expected) {
        if (toks[i].type != t) return false;
        ++i;
    }
    return toks.back().is_eof();
}

SourceLocation loc(std::uint32_t line, std::uint32_t column) {
    return SourceLocation{line, column};
}

// ---- basics ----

void empty_source() {
    Lexer lx("");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 1);
    CHECK(toks[0].is_eof());
    CHECK(toks[0].lexeme.empty());
    CHECK(toks[0].location == loc(1, 1));
    CHECK(!lx.has_errors());
}

void whitespace_only() {
    CHECK(same_types("   " + TAB + NL + NL + CR + NL + " ", {}));
}

void eof_is_repeatable() {
    Lexer lx("x");
    CHECK(lx.next_token().type == T::Identifier);
    for (int i = 0; i < 3; ++i) {
        const Token t = lx.next_token();
        CHECK(t.is_eof());
        CHECK(t.location == loc(1, 2));
    }
}

void variable_declaration() {
    const std::string src = "let x: int = 42;";
    CHECK(same_types(src, {T::KwLet, T::Identifier, T::Colon, T::KwInt,
                           T::Assign, T::IntLiteral, T::Semicolon}));
    const auto toks = lex(src);
    CHECK(toks[1].lexeme == "x");
    CHECK(toks[5].lexeme == "42");
    CHECK(toks[5].location == loc(1, 14));
}

void identifiers() {
    const auto toks = lex("foo _bar baz9 _ a_b_c");
    CHECK(toks.size() == 6);
    for (int i = 0; i < 5; ++i) CHECK(toks[i].type == T::Identifier);
    CHECK(toks[1].lexeme == "_bar");
    CHECK(toks[2].lexeme == "baz9");
    CHECK(toks[3].lexeme == "_");
}

void keywords() {
    for (int i = static_cast<int>(T::KwLet); i <= static_cast<int>(T::KwVoid); ++i) {
        const TokenType type = static_cast<TokenType>(i);
        const auto toks = lex(std::string(token_text(type)));
        CHECK(toks.size() == 2);
        CHECK(toks[0].type == type);
    }
    CHECK(same_types("letter lets let", {T::Identifier, T::Identifier, T::KwLet}));
    CHECK(same_types("Let LET", {T::Identifier, T::Identifier}));
    CHECK(same_types("true false", {T::KwTrue, T::KwFalse}));
}

// ---- numbers ----

void numbers() {
    const auto toks = lex("0 123 3.14 1e5 1.5e-3 2E+2");
    CHECK(toks.size() == 7);
    CHECK(toks[0].type == T::IntLiteral);
    CHECK(toks[1].type == T::IntLiteral);
    CHECK(toks[2].type == T::FloatLiteral);
    CHECK(toks[3].type == T::FloatLiteral);
    CHECK(toks[4].type == T::FloatLiteral);
    CHECK(toks[5].type == T::FloatLiteral);
    CHECK(toks[2].lexeme == "3.14");
    CHECK(toks[4].lexeme == "1.5e-3");
    CHECK(toks[5].lexeme == "2E+2");
}

void number_edge_cases() {
    CHECK(same_types("1.", {T::IntLiteral, T::Dot}));
    CHECK(same_types(".5", {T::Dot, T::IntLiteral}));
    CHECK(same_types("1.5.2", {T::FloatLiteral, T::Dot, T::IntLiteral}));
    CHECK(same_types("-5", {T::Minus, T::IntLiteral}));
}

void malformed_numbers() {
    Lexer a("1e");
    const auto ta = a.tokenize();
    CHECK(ta[0].type == T::Error);
    CHECK(ta[0].lexeme == "1e");
    CHECK(a.diagnostics().size() == 1);

    CHECK(same_types("1e+", {T::Error}));

    Lexer b("12abc");
    const auto tb = b.tokenize();
    CHECK(tb[0].type == T::Error);
    CHECK(tb[0].lexeme == "12abc");
    CHECK(b.diagnostics().size() == 1);
}

// ---- strings and chars ----

void strings() {
    const auto toks = lex(R"s("hello world")s");
    CHECK(toks.size() == 2);
    CHECK(toks[0].type == T::StringLiteral);
    CHECK(toks[0].lexeme == R"s("hello world")s");
    CHECK(same_types(R"s("")s", {T::StringLiteral}));
    CHECK(same_types(R"s("// not a comment")s", {T::StringLiteral}));
}

void string_escapes() {
    const std::string ok = "\"a" + BS + "nb" + BS + "\"c\"";
    CHECK(same_types(ok, {T::StringLiteral}));

    Lexer lx("\"a" + BS + "qb\"");
    const auto toks = lx.tokenize();
    CHECK(toks[0].type == T::Error);
    CHECK(lx.diagnostics().size() == 1);
    CHECK(lx.diagnostics()[0].location == loc(1, 3));
}

void unterminated_string_at_eof() {
    Lexer lx(R"s("abc)s");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 2);
    CHECK(toks[0].type == T::Error);
    CHECK(toks[0].lexeme == R"s("abc)s");
    CHECK(lx.diagnostics().size() == 1);
    CHECK(lx.diagnostics()[0].message == "unterminated string literal");
    CHECK(same_types("\"abc" + BS, {T::Error}));
}

void unterminated_string_at_newline() {
    Lexer lx("\"abc" + NL + "let");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 3);
    CHECK(toks[0].type == T::Error);
    CHECK(toks[1].type == T::KwLet);
    CHECK(toks[1].location == loc(2, 1));
}

void char_literals() {
    CHECK(same_types("'a'", {T::CharLiteral}));
    CHECK(same_types("'" + BS + "n'", {T::CharLiteral}));
    CHECK(lex("'" + BS + "n'")[0].lexeme.size() == 4);
    CHECK(same_types("''", {T::Error}));
    CHECK(same_types("'ab'", {T::Error}));
    CHECK(same_types("'a", {T::Error}));
    CHECK(same_types("'" + BS + "q'", {T::Error}));
}

// ---- operators and punctuation ----

void arithmetic_expression() {
    CHECK(same_types("a + b * (c - 1) / 2 % 3",
                     {T::Identifier, T::Plus, T::Identifier, T::Star, T::LParen,
                      T::Identifier, T::Minus, T::IntLiteral, T::RParen, T::Slash,
                      T::IntLiteral, T::Percent, T::IntLiteral}));
}

void comparison_expression() {
    CHECK(same_types("a == b != c < d <= e > f >= g",
                     {T::Identifier, T::EqualEqual, T::Identifier, T::BangEqual,
                      T::Identifier, T::Less, T::Identifier, T::LessEqual,
                      T::Identifier, T::Greater, T::Identifier, T::GreaterEqual,
                      T::Identifier}));
}

void logical_expression() {
    CHECK(same_types("!a && b || c",
                     {T::Bang, T::Identifier, T::AmpAmp, T::Identifier,
                      T::PipePipe, T::Identifier}));
}

void lone_ampersand_and_pipe_are_errors() {
    Lexer a("a & b");
    CHECK(a.tokenize()[1].type == T::Error);
    CHECK(a.diagnostics().size() == 1);
    CHECK(same_types("a | b", {T::Identifier, T::Error, T::Identifier}));
}

void assignment_operators() {
    CHECK(same_types("= += -= *= /= %= ->",
                     {T::Assign, T::PlusAssign, T::MinusAssign, T::StarAssign,
                      T::SlashAssign, T::PercentAssign, T::Arrow}));
}

void maximal_munch() {
    CHECK(same_types("a===b", {T::Identifier, T::EqualEqual, T::Assign, T::Identifier}));
    CHECK(same_types("! =", {T::Bang, T::Assign}));
    CHECK(same_types("a->b", {T::Identifier, T::Arrow, T::Identifier}));
    CHECK(same_types("a<=b", {T::Identifier, T::LessEqual, T::Identifier}));
}

void punctuation() {
    CHECK(same_types("( ) { } [ ] , ; : .",
                     {T::LParen, T::RParen, T::LBrace, T::RBrace, T::LBracket,
                      T::RBracket, T::Comma, T::Semicolon, T::Colon, T::Dot}));
}

// ---- comments ----

void line_comments() {
    CHECK(same_types("// hello", {}));
    CHECK(same_types("a // c" + NL + "b", {T::Identifier, T::Identifier}));
    CHECK(same_types("a / b", {T::Identifier, T::Slash, T::Identifier}));
    CHECK(same_types("a /= b", {T::Identifier, T::SlashAssign, T::Identifier}));
}

void block_comments() {
    CHECK(same_types("/**/", {}));
    CHECK(same_types("a /* x */ b", {T::Identifier, T::Identifier}));
    CHECK(same_types("a /* x" + NL + "y */ b", {T::Identifier, T::Identifier}));
    CHECK(same_types("/* * / */x", {T::Identifier}));
    CHECK(same_types("/* a *//* b */x", {T::Identifier}));
}

void unterminated_block_comment() {
    Lexer lx("/* open");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 2);
    CHECK(toks[0].type == T::Error);
    CHECK(toks[1].is_eof());
    CHECK(lx.diagnostics().size() == 1);
    CHECK(lx.diagnostics()[0].message == "unterminated block comment");
    CHECK(lx.diagnostics()[0].location == loc(1, 1));
}

// ---- locations ----

void multiple_lines() {
    const auto toks = lex("let x" + NL + "  y");
    CHECK(toks[0].location == loc(1, 1));
    CHECK(toks[1].location == loc(1, 5));
    CHECK(toks[2].location == loc(2, 3));
    CHECK(toks[3].location == loc(2, 4));
}

void tabs_and_crlf() {
    const auto tabs = lex("a" + TAB + "b");
    CHECK(tabs[1].location == loc(1, 3));
    const auto crlf = lex("a" + CR + NL + "b");
    CHECK(crlf[1].location == loc(2, 1));
}

void eof_location_after_trailing_newline() {
    const auto toks = lex("ab" + NL);
    CHECK(toks.back().location == loc(2, 1));
}

void location_after_multiline_comment() {
    const auto toks = lex("/* a" + NL + "b */ x");
    CHECK(toks[0].type == T::Identifier);
    CHECK(toks[0].location == loc(2, 6));
}

// ---- invalid input ----

void invalid_characters() {
    Lexer lx("a @ b");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 4);
    CHECK(toks[1].type == T::Error);
    CHECK(toks[1].lexeme == "@");
    CHECK(toks[2].type == T::Identifier);
    CHECK(lx.diagnostics().size() == 1);
    CHECK(lx.diagnostics()[0].message == "unexpected character '@'");
    CHECK(lx.diagnostics()[0].location == loc(1, 3));

    CHECK(same_types("#$", {T::Error, T::Error}));
}

void nul_and_utf8_characters() {
    Lexer nul(std::string(1, static_cast<char>(0)));
    const auto nt = nul.tokenize();
    CHECK(nt[0].type == T::Error);
    CHECK(nt[0].lexeme.size() == 1);
    CHECK(nul.diagnostics()[0].message == "unexpected character (code 0)");

    std::string utf8;
    utf8.push_back(static_cast<char>(0xC3));
    utf8.push_back(static_cast<char>(0xA9));
    const auto ut = lex(utf8);
    CHECK(ut.size() == 2);
    CHECK(ut[0].type == T::Error);
    CHECK(ut[0].lexeme.size() == 2);
}

void errors_do_not_stop_lexing() {
    Lexer lx("let x = 1 @");
    const auto toks = lx.tokenize();
    CHECK(toks.size() == 6);
    CHECK(toks[4].type == T::Error);
    CHECK(toks[5].is_eof());
    CHECK(lx.diagnostics().size() == 1);
    CHECK(lx.diagnostics()[0].location == loc(1, 11));
}

void clean_input_has_no_diagnostics() {
    Lexer lx("let x = 1;");
    lx.tokenize();
    CHECK(!lx.has_errors());
    CHECK(lx.diagnostics().empty());
}

// ---- reproducibility ----

void deterministic_output() {
    const std::string src = "let s = \"hi\"; // c" + NL + "x += 1.5e3 @";
    CHECK(lex(src) == lex(src));
}

void next_token_matches_tokenize() {
    const std::string src = "fn f(a: int) -> int { return a * 2; }";
    Lexer lx(src);
    std::vector<Token> streamed;
    for (;;) {
        streamed.push_back(lx.next_token());
        if (streamed.back().is_eof()) break;
    }
    CHECK(streamed == lex(src));
}

}  // namespace

int main() {
    return run_all({
        {"empty_source", empty_source},
        {"whitespace_only", whitespace_only},
        {"eof_is_repeatable", eof_is_repeatable},
        {"variable_declaration", variable_declaration},
        {"identifiers", identifiers},
        {"keywords", keywords},
        {"numbers", numbers},
        {"number_edge_cases", number_edge_cases},
        {"malformed_numbers", malformed_numbers},
        {"strings", strings},
        {"string_escapes", string_escapes},
        {"unterminated_string_at_eof", unterminated_string_at_eof},
        {"unterminated_string_at_newline", unterminated_string_at_newline},
        {"char_literals", char_literals},
        {"arithmetic_expression", arithmetic_expression},
        {"comparison_expression", comparison_expression},
        {"logical_expression", logical_expression},
        {"lone_ampersand_and_pipe_are_errors", lone_ampersand_and_pipe_are_errors},
        {"assignment_operators", assignment_operators},
        {"maximal_munch", maximal_munch},
        {"punctuation", punctuation},
        {"line_comments", line_comments},
        {"block_comments", block_comments},
        {"unterminated_block_comment", unterminated_block_comment},
        {"multiple_lines", multiple_lines},
        {"tabs_and_crlf", tabs_and_crlf},
        {"eof_location_after_trailing_newline", eof_location_after_trailing_newline},
        {"location_after_multiline_comment", location_after_multiline_comment},
        {"invalid_characters", invalid_characters},
        {"nul_and_utf8_characters", nul_and_utf8_characters},
        {"errors_do_not_stop_lexing", errors_do_not_stop_lexing},
        {"clean_input_has_no_diagnostics", clean_input_has_no_diagnostics},
        {"deterministic_output", deterministic_output},
        {"next_token_matches_tokenize", next_token_matches_tokenize},
    });
}
