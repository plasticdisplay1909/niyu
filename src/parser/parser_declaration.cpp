#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "niyu/parser/parser.hpp"

namespace niyu {

ast::DeclPtr Parser::parseTopLevelDeclaration() {
    if (check(TokenType::KwLet)) return parseVariableDeclaration();
    if (check(TokenType::KwFn)) return parseFunctionDeclaration();
    fail(peek(), "expected declaration");
}

ast::StmtPtr Parser::parseDeclaration() {
    if (check(TokenType::KwLet)) return parseVariableDeclaration();
    if (check(TokenType::KwFn)) fail(peek(), "nested function declarations are not supported");
    return parseStatement();
}

ast::DeclPtr Parser::parseVariableDeclaration() {
    const Token& keyword = advance();  // 'let'
    const Token& name = expect(TokenType::Identifier, "expected variable name after 'let'");

    std::optional<ast::TypeRef> type;
    if (match(TokenType::Colon)) type = parseType();

    ast::ExprPtr initializer;
    if (match(TokenType::Assign)) initializer = parseExpression();

    if (!type && !initializer) {
        report(name, "variable declaration needs a type or an initializer");
    }
    expect(TokenType::Semicolon, "expected ';' after variable declaration");

    return std::make_unique<ast::VarDecl>(name.lexeme, type, std::move(initializer),
                                          keyword.location);
}

ast::DeclPtr Parser::parseFunctionDeclaration() {
    const Token& keyword = advance();  // 'fn'
    const Token& name = expect(TokenType::Identifier, "expected function name after 'fn'");
    expect(TokenType::LParen, "expected '(' after function name");

    std::vector<ast::Param> params;
    if (!check(TokenType::RParen)) {
        do {
            const Token& param = expect(TokenType::Identifier, "expected parameter name");
            expect(TokenType::Colon, "expected ':' after parameter name");
            params.push_back(ast::Param{param.lexeme, parseType(), param.location});
        } while (match(TokenType::Comma));
    }
    expect(TokenType::RParen, "expected ')' after parameters");

    std::optional<ast::TypeRef> returnType;
    if (match(TokenType::Arrow)) returnType = parseType();

    if (!check(TokenType::LBrace)) fail(peek(), "expected '{' before function body");
    auto body = parseBlock();

    return std::make_unique<ast::FunctionDecl>(name.lexeme, std::move(params), returnType,
                                               std::move(body), keyword.location);
}

ast::TypeRef Parser::parseType() {
    const Token& tok = peek();
    ast::TypeKind kind = ast::TypeKind::Void;
    switch (tok.type) {
        case TokenType::KwInt:    kind = ast::TypeKind::Int;    break;
        case TokenType::KwFloat:  kind = ast::TypeKind::Float;  break;
        case TokenType::KwBool:   kind = ast::TypeKind::Bool;   break;
        case TokenType::KwString: kind = ast::TypeKind::String; break;
        case TokenType::KwChar:   kind = ast::TypeKind::Char;   break;
        case TokenType::KwVoid:   kind = ast::TypeKind::Void;   break;
        default: fail(tok, "expected type");
    }
    advance();
    return ast::TypeRef{kind, tok.location};
}

}  // namespace niyu
