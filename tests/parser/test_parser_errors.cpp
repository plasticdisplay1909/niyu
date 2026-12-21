#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "niyu/parser/parser.hpp"

using namespace niyu;

namespace {

Token tok(TokenType t, std::string lexeme, std::uint32_t line, std::uint32_t col) {
    return Token(t, std::move(lexeme), SourceLocation{line, col});
}

ParserResult run(const std::vector<Token>& tokens) {
    return Parser(tokens).parse();
}

}  // namespace

TEST(ParserErrors, EmptyInputIsValid) {
    std::vector<Token> t{tok(TokenType::EndOfFile, "", 1, 1)};
    auto r = run(t);
    EXPECT_TRUE(r.ok());
    ASSERT_NE(r.program, nullptr);
}

TEST(ParserErrors, MissingSemicolonReportedAtEof) {
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Identifier, "x", 1, 5),
        tok(TokenType::Assign, "=", 1, 7),
        tok(TokenType::IntLiteral, "1", 1, 9),
        tok(TokenType::EndOfFile, "", 1, 10)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 10}));
    EXPECT_TRUE(r.errors[0].found.empty());
    EXPECT_FALSE(r.errors[0].message.empty());
}

TEST(ParserErrors, UnexpectedTokenAfterLet) {
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Assign, "=", 1, 5),
        tok(TokenType::IntLiteral, "1", 1, 7),
        tok(TokenType::Semicolon, ";", 1, 8),
        tok(TokenType::EndOfFile, "", 1, 9)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 5}));
    EXPECT_EQ(r.errors[0].found, "=");
}

TEST(ParserErrors, MissingRightParenInParameters) {
    std::vector<Token> t{
        tok(TokenType::KwFn, "fn", 1, 1),
        tok(TokenType::Identifier, "f", 1, 4),
        tok(TokenType::LParen, "(", 1, 5),
        tok(TokenType::Identifier, "a", 1, 6),
        tok(TokenType::Colon, ":", 1, 7),
        tok(TokenType::KwInt, "int", 1, 9),
        tok(TokenType::LBrace, "{", 1, 13),
        tok(TokenType::RBrace, "}", 1, 15),
        tok(TokenType::EndOfFile, "", 1, 16)};
    auto r = run(t);
    ASSERT_GE(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 13}));
    EXPECT_EQ(r.errors[0].found, "{");
}

TEST(ParserErrors, UnterminatedBlockReportedAtEof) {
    std::vector<Token> t{
        tok(TokenType::KwFn, "fn", 1, 1),
        tok(TokenType::Identifier, "f", 1, 4),
        tok(TokenType::LParen, "(", 1, 5),
        tok(TokenType::RParen, ")", 1, 6),
        tok(TokenType::LBrace, "{", 1, 8),
        tok(TokenType::EndOfFile, "", 2, 1)};
    auto r = run(t);
    ASSERT_GE(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{2, 1}));
    EXPECT_TRUE(r.errors[0].found.empty());
}

TEST(ParserErrors, LexicalErrorTokenIsReported) {
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Identifier, "x", 1, 5),
        tok(TokenType::Assign, "=", 1, 7),
        tok(TokenType::Error, "@", 1, 9),
        tok(TokenType::Semicolon, ";", 1, 10),
        tok(TokenType::EndOfFile, "", 1, 11)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 9}));
    EXPECT_EQ(r.errors[0].found, "@");
}

TEST(ParserErrors, ErrorsAreDeterministic) {
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Assign, "=", 1, 5),
        tok(TokenType::EndOfFile, "", 1, 6)};
    auto a = run(t);
    auto b = run(t);
    ASSERT_EQ(a.errors.size(), b.errors.size());
    for (std::size_t i = 0; i < a.errors.size(); ++i) {
        EXPECT_EQ(a.errors[i].message, b.errors[i].message);
        EXPECT_EQ(a.errors[i].location, b.errors[i].location);
    }
}
