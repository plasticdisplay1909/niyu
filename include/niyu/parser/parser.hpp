#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

#include "niyu/ast/program.hpp"
#include "niyu/lexer/token.hpp"
#include "niyu/parser/parser_error.hpp"
#include "niyu/parser/parser_result.hpp"

namespace niyu {

    class Parser {
        public:
            // Parses a sequence of tokens and construct an AST
            explicit Parser(std::span<const Token> tokens);
            
            // Parse token sequence and return AST with along with error
            [[nodiscard]] ParserResult parse();

        private:
            // Internal exception to abort current parsing operation
            struct ParseAbort {};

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
            ast::StmtPtr parseDeclaration();
            ast::StmtPtr parseVariableDeclaration();
            ast::StmtPtr parseFunctionDeclaration();
            bool matchType();  // consumes a type keyword or identifier

            // Statements (parser_statement.cpp)
            ast::StmtPtr parseStatement();
            ast::StmtPtr parseBlock();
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
            ast::ExprPtr parseCall(ast::ExprPtr callee);
            ast::ExprPtr parseIndex(ast::ExprPtr object);
            ast::ExprPtr parseMember(ast::ExprPtr object);
            ast::ExprPtr parseGrouping();
            ast::ExprPtr parseArrayLiteral();

            std::span<const Token> tokens_;
            std::size_t current_ = 0;
            std::vector<ParserError> errors_;
    };

} 