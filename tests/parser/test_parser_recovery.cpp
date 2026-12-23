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

TEST(ParserRecovery, ReportsEachBadDeclarationAndSkipsGoodOne) {
    // let = 1;  /  let y = 2;  /  let = 3;
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Assign, "=", 1, 5),
        tok(TokenType::IntLiteral, "1", 1, 7),
        tok(TokenType::Semicolon, ";", 1, 8),
        tok(TokenType::KwLet, "let", 2, 1),
        tok(TokenType::Identifier, "y", 2, 5),
        tok(TokenType::Assign, "=", 2, 7),
        tok(TokenType::IntLiteral, "2", 2, 9),
        tok(TokenType::Semicolon, ";", 2, 10),
        tok(TokenType::KwLet, "let", 3, 1),
        tok(TokenType::Assign, "=", 3, 5),
        tok(TokenType::IntLiteral, "3", 3, 7),
        tok(TokenType::Semicolon, ";", 3, 8),
        tok(TokenType::EndOfFile, "", 4, 1)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 2u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 5}));
    EXPECT_EQ(r.errors[1].location, (SourceLocation{3, 5}));
    ASSERT_NE(r.program, nullptr);
}

TEST(ParserRecovery, StrayRightBraceDoesNotCascade) {
    // }  let x = 1;
    std::vector<Token> t{
        tok(TokenType::RBrace, "}", 1, 1),
        tok(TokenType::KwLet, "let", 2, 1),
        tok(TokenType::Identifier, "x", 2, 5),
        tok(TokenType::Assign, "=", 2, 7),
        tok(TokenType::IntLiteral, "1", 2, 9),
        tok(TokenType::Semicolon, ";", 2, 10),
        tok(TokenType::EndOfFile, "", 3, 1)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 1}));
}

TEST(ParserRecovery, TerminatesOnRepeatedKeywords) {
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::KwLet, "let", 1, 5),
        tok(TokenType::KwLet, "let", 1, 9),
        tok(TokenType::EndOfFile, "", 1, 12)};
    auto r = run(t);
    EXPECT_FALSE(r.ok());
    EXPECT_LE(r.errors.size(), 3u);
}

TEST(ParserRecovery, RecoversAtNextStatementKeyword) {
    // let x = ) while  -> error at ')', recovery stops at 'while'
    std::vector<Token> t{
        tok(TokenType::KwLet, "let", 1, 1),
        tok(TokenType::Identifier, "x", 1, 5),
        tok(TokenType::Assign, "=", 1, 7),
        tok(TokenType::RParen, ")", 1, 9),
        tok(TokenType::KwReturn, "return", 2, 1),
        tok(TokenType::Semicolon, ";", 2, 7),
        tok(TokenType::EndOfFile, "", 3, 1)};
    auto r = run(t);
    ASSERT_EQ(r.errors.size(), 1u);
    EXPECT_EQ(r.errors[0].location, (SourceLocation{1, 9}));
}
