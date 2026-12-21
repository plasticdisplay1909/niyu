#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "niyu/ast/declaration.hpp"
#include "niyu/ast/expression.hpp"
#include "niyu/ast/program.hpp"
#include "niyu/ast/statement.hpp"
#include "niyu/lexer/token.hpp"
#include "niyu/parser/parser_error.hpp"
#include "niyu/parser/parser_result.hpp"

namespace niyu {

class Parser {
public:
    // The token span must outlive the parser and end with TokenType::EndOfFile.
    explicit Parser(std::span<const Token> tokens);

    [[nodiscard]] ParserResult parse();

private:
    struct ParseAbort {};  // thrown internally, caught at synchronization points

    // Token navigation (parser.cpp)
    [[nodiscard]] const Token& peek(std::size_t offset = 0) const noexcept;
    [[nodiscard]] const Token& previous() const noexcept;
    [[nodiscard]] bool atEnd() const noexcept;
    [[nodiscard]] bool check(TokenType type) const noexcept;
    const Token& advance() noexcept;
    bool match(TokenType type) noexcept;
    const Token& expect(TokenType type, std::string_view message);

    // Errors and recovery (parser.cpp)
    [[noreturn]] void fail(const Token& at, std::string_view message);
    void report(const Token& at, std::string_view message);
    void synchronize() noexcept;

    // Declarations (parser_declaration.cpp)
    ast::DeclPtr parseTopLevelDeclaration();  // `let` or `fn` only
    ast::StmtPtr parseDeclaration();          // block level: `let` or a statement
    ast::DeclPtr parseVariableDeclaration();
    ast::DeclPtr parseFunctionDeclaration();
    ast::TypeRef parseType();

    // Statements (parser_statement.cpp)
    ast::StmtPtr parseStatement();
    std::unique_ptr<const ast::BlockStmt> parseBlock();
    ast::StmtPtr parseIfStatement();
    ast::StmtPtr parseWhileStatement();
    ast::StmtPtr parseForStatement();
    ast::StmtPtr parseReturnStatement();
    ast::StmtPtr parseBreakStatement();
    ast::StmtPtr parseContinueStatement();
    ast::StmtPtr parseExpressionStatement();

    // Expressions, Pratt parsing (parser_expression.cpp)
    ast::ExprPtr parseExpression(int minBindingPower = 0);
    ast::ExprPtr parsePrefix();
    ast::ExprPtr parseInfix(ast::ExprPtr left, const Token& op);
    ast::ExprPtr parseLiteral();
    ast::ExprPtr parseGrouping();
    ast::ExprPtr parseArrayLiteral();
    ast::ExprPtr parseCall(ast::ExprPtr callee);
    ast::ExprPtr parseIndex(ast::ExprPtr object);
    ast::ExprPtr parseMember(ast::ExprPtr object);

    std::span<const Token> tokens_;
    std::size_t current_ = 0;
    std::vector<ParserError> errors_;
};

}  // namespace niyu
