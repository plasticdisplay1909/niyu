#include <memory>
#include <utility>
#include <vector>

#include "niyu/parser/parser.hpp"

namespace niyu {

ast::StmtPtr Parser::parseStatement() {
    switch (peek().type) {
        case TokenType::LBrace:     return parseBlock();
        case TokenType::KwIf:       return parseIfStatement();
        case TokenType::KwWhile:    return parseWhileStatement();
        case TokenType::KwFor:      return parseForStatement();
        case TokenType::KwReturn:   return parseReturnStatement();
        case TokenType::KwBreak:    return parseBreakStatement();
        case TokenType::KwContinue: return parseContinueStatement();
        default:                    return parseExpressionStatement();
    }
}

std::unique_ptr<const ast::BlockStmt> Parser::parseBlock() {
    const Token& open = expect(TokenType::LBrace, "expected '{'");

    std::vector<ast::StmtPtr> statements;
    ++blockDepth_;
    while (!check(TokenType::RBrace) && !atEnd()) {
        const std::size_t before = current_;
        try {
            statements.push_back(parseDeclaration());
        } catch (const ParseAbort&) {
            synchronize();
            if (current_ == before) advance();  // guarantee progress
        }
    }
    --blockDepth_;

    expect(TokenType::RBrace, "expected '}' to close block");
    return std::make_unique<ast::BlockStmt>(std::move(statements), open.location);
}

ast::StmtPtr Parser::parseIfStatement() {
    const Token& keyword = advance();  // 'if'
    expect(TokenType::LParen, "expected '(' after 'if'");
    auto condition = parseExpression();
    expect(TokenType::RParen, "expected ')' after condition");

    auto thenBranch = parseStatement();
    ast::StmtPtr elseBranch;
    if (match(TokenType::KwElse)) elseBranch = parseStatement();  // `else if` nests an IfStmt

    return std::make_unique<ast::IfStmt>(std::move(condition), std::move(thenBranch),
                                         std::move(elseBranch), keyword.location);
}

ast::StmtPtr Parser::parseWhileStatement() {
    const Token& keyword = advance();  // 'while'
    expect(TokenType::LParen, "expected '(' after 'while'");
    auto condition = parseExpression();
    expect(TokenType::RParen, "expected ')' after condition");
    auto body = parseStatement();
    return std::make_unique<ast::WhileStmt>(std::move(condition), std::move(body),
                                            keyword.location);
}

ast::StmtPtr Parser::parseForStatement() {
    const Token& keyword = advance();  // 'for'
    expect(TokenType::LParen, "expected '(' after 'for'");

    ast::StmtPtr init;
    if (!match(TokenType::Semicolon)) {
        init = check(TokenType::KwLet) ? ast::StmtPtr(parseVariableDeclaration())
                                       : parseExpressionStatement();
    }

    ast::ExprPtr condition;
    if (!check(TokenType::Semicolon)) condition = parseExpression();
    expect(TokenType::Semicolon, "expected ';' after loop condition");

    ast::ExprPtr increment;
    if (!check(TokenType::RParen)) increment = parseExpression();
    expect(TokenType::RParen, "expected ')' after for clauses");

    auto body = parseStatement();
    return std::make_unique<ast::ForStmt>(std::move(init), std::move(condition),
                                          std::move(increment), std::move(body),
                                          keyword.location);
}

ast::StmtPtr Parser::parseReturnStatement() {
    const Token& keyword = advance();  // 'return'
    ast::ExprPtr value;
    if (!check(TokenType::Semicolon)) value = parseExpression();
    expect(TokenType::Semicolon, "expected ';' after return statement");
    return std::make_unique<ast::ReturnStmt>(std::move(value), keyword.location);
}

ast::StmtPtr Parser::parseBreakStatement() {
    const Token& keyword = advance();  // 'break'
    expect(TokenType::Semicolon, "expected ';' after 'break'");
    return std::make_unique<ast::BreakStmt>(keyword.location);
}

ast::StmtPtr Parser::parseContinueStatement() {
    const Token& keyword = advance();  // 'continue'
    expect(TokenType::Semicolon, "expected ';' after 'continue'");
    return std::make_unique<ast::ContinueStmt>(keyword.location);
}

ast::StmtPtr Parser::parseExpressionStatement() {
    const Token& first = peek();
    auto expression = parseExpression();
    expect(TokenType::Semicolon, "expected ';' after expression");
    return std::make_unique<ast::ExprStmt>(std::move(expression), first.location);
}

}  // namespace niyu
