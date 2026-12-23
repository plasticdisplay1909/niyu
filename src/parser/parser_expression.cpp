#include <cerrno>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "niyu/parser/parser.hpp"

namespace niyu {

namespace {

struct BindingPower {
    int left;
    int right;
};

// Prefix operators bind tighter than `*`; postfix (call, index, member) binds
// tighter than everything and is handled directly in parseExpression.
constexpr int kUnaryBindingPower = 15;

std::optional<BindingPower> infixBindingPower(TokenType type) noexcept {
    switch (type) {
        case TokenType::Assign:
        case TokenType::PlusAssign:
        case TokenType::MinusAssign:
        case TokenType::StarAssign:
        case TokenType::SlashAssign:
        case TokenType::PercentAssign:
            return BindingPower{2, 1};  // right-associative
        case TokenType::PipePipe:
            return BindingPower{3, 4};
        case TokenType::AmpAmp:
            return BindingPower{5, 6};
        case TokenType::EqualEqual:
        case TokenType::BangEqual:
            return BindingPower{7, 8};
        case TokenType::Less:
        case TokenType::LessEqual:
        case TokenType::Greater:
        case TokenType::GreaterEqual:
            return BindingPower{9, 10};
        case TokenType::Plus:
        case TokenType::Minus:
            return BindingPower{11, 12};
        case TokenType::Star:
        case TokenType::Slash:
        case TokenType::Percent:
            return BindingPower{13, 14};
        default:
            return std::nullopt;
    }
}

bool isAssignment(TokenType type) noexcept {
    switch (type) {
        case TokenType::Assign:
        case TokenType::PlusAssign:
        case TokenType::MinusAssign:
        case TokenType::StarAssign:
        case TokenType::SlashAssign:
        case TokenType::PercentAssign:
            return true;
        default:
            return false;
    }
}

bool isAssignable(const ast::Expr& expr) noexcept {
    switch (expr.kind()) {
        case ast::NodeKind::Identifier:
        case ast::NodeKind::Index:
        case ast::NodeKind::Member:
            return true;
        default:
            return false;
    }
}

// Decodes escape sequences in a literal body (surrounding quotes removed).
std::optional<std::string> unescape(std::string_view body) {
    std::string out;
    out.reserve(body.size());
    for (std::size_t i = 0; i < body.size(); ++i) {
        if (body[i] != '\\') {
            out += body[i];
            continue;
        }
        if (++i == body.size()) return std::nullopt;
        switch (body[i]) {
            case 'n':  out += '\n'; break;
            case 't':  out += '\t'; break;
            case 'r':  out += '\r'; break;
            case '0':  out += '\0'; break;
            case '\\': out += '\\'; break;
            case '\'': out += '\''; break;
            case '"':  out += '"';  break;
            default:   return std::nullopt;
        }
    }
    return out;
}

}  // namespace

ast::ExprPtr Parser::parseExpression(int minBindingPower) {
    ast::ExprPtr left = parsePrefix();

    for (;;) {
        const Token& tok = peek();

        if (match(TokenType::LParen)) {
            left = parseCall(std::move(left));
            continue;
        }
        if (match(TokenType::LBracket)) {
            left = parseIndex(std::move(left));
            continue;
        }
        if (match(TokenType::Dot)) {
            left = parseMember(std::move(left));
            continue;
        }

        const auto bp = infixBindingPower(tok.type);
        if (!bp || bp->left < minBindingPower) break;

        advance();
        left = parseInfix(std::move(left), tok);
    }
    return left;
}

ast::ExprPtr Parser::parsePrefix() {
    const Token& tok = peek();
    switch (tok.type) {
        case TokenType::IntLiteral:
        case TokenType::FloatLiteral:
        case TokenType::StringLiteral:
        case TokenType::CharLiteral:
        case TokenType::KwTrue:
        case TokenType::KwFalse:
            return parseLiteral();
        case TokenType::Identifier:
            advance();
            return std::make_unique<ast::IdentifierExpr>(tok.lexeme, tok.location);
        case TokenType::LParen:
            return parseGrouping();
        case TokenType::LBracket:
            return parseArrayLiteral();
        case TokenType::Minus:
        case TokenType::Bang: {
            advance();
            auto operand = parseExpression(kUnaryBindingPower);
            return std::make_unique<ast::UnaryExpr>(tok.type, std::move(operand), tok.location);
        }
        default:
            fail(tok, "expected expression");
    }
}

ast::ExprPtr Parser::parseInfix(ast::ExprPtr left, const Token& op) {
    const auto bp = infixBindingPower(op.type);
    auto right = parseExpression(bp->right);
    const SourceLocation location = left->location();

    if (isAssignment(op.type)) {
        if (!isAssignable(*left)) report(op, "invalid assignment target");
        return std::make_unique<ast::AssignExpr>(op.type, std::move(left), std::move(right),
                                                 location);
    }
    return std::make_unique<ast::BinaryExpr>(op.type, std::move(left), std::move(right),
                                             location);
}

ast::ExprPtr Parser::parseLiteral() {
    const Token& tok = advance();
    const std::string& text = tok.lexeme;

    switch (tok.type) {
        case TokenType::IntLiteral: {
            std::int64_t value = 0;
            const char* first = text.data();
            const char* last = first + text.size();
            const auto [ptr, ec] = std::from_chars(first, last, value);
            if (ec != std::errc{} || ptr != last) fail(tok, "invalid integer literal");
            return std::make_unique<ast::LiteralExpr>(ast::LiteralValue{value}, tok.location);
        }
        case TokenType::FloatLiteral: {
            errno = 0;
            char* end = nullptr;
            const double value = std::strtod(text.c_str(), &end);
            if (end != text.c_str() + text.size() || errno == ERANGE) {
                fail(tok, "invalid float literal");
            }
            return std::make_unique<ast::LiteralExpr>(ast::LiteralValue{value}, tok.location);
        }
        case TokenType::StringLiteral: {
            if (text.size() < 2 || text.front() != '"' || text.back() != '"') {
                fail(tok, "malformed string literal");
            }
            auto body = unescape(std::string_view(text).substr(1, text.size() - 2));
            if (!body) fail(tok, "invalid escape sequence in string literal");
            return std::make_unique<ast::LiteralExpr>(ast::LiteralValue{std::move(*body)},
                                                      tok.location);
        }
        case TokenType::CharLiteral: {
            if (text.size() < 3 || text.front() != '\'' || text.back() != '\'') {
                fail(tok, "malformed character literal");
            }
            auto body = unescape(std::string_view(text).substr(1, text.size() - 2));
            if (!body || body->size() != 1) fail(tok, "invalid character literal");
            return std::make_unique<ast::LiteralExpr>(ast::LiteralValue{(*body)[0]},
                                                      tok.location);
        }
        default:  // KwTrue / KwFalse
            return std::make_unique<ast::LiteralExpr>(
                ast::LiteralValue{tok.type == TokenType::KwTrue}, tok.location);
    }
}

ast::ExprPtr Parser::parseGrouping() {
    advance();  // '('
    auto expr = parseExpression();
    expect(TokenType::RParen, "expected ')' after expression");
    return expr;  // the AST has no grouping node
}

ast::ExprPtr Parser::parseArrayLiteral() {
    const Token& open = advance();  // '['
    std::vector<ast::ExprPtr> elements;
    if (!check(TokenType::RBracket)) {
        do {
            elements.push_back(parseExpression());
        } while (match(TokenType::Comma));
    }
    expect(TokenType::RBracket, "expected ']' after array elements");
    return std::make_unique<ast::ArrayLiteralExpr>(std::move(elements), open.location);
}

ast::ExprPtr Parser::parseCall(ast::ExprPtr callee) {
    std::vector<ast::ExprPtr> arguments;
    if (!check(TokenType::RParen)) {
        do {
            arguments.push_back(parseExpression());
        } while (match(TokenType::Comma));
    }
    expect(TokenType::RParen, "expected ')' after arguments");
    const SourceLocation location = callee->location();
    return std::make_unique<ast::CallExpr>(std::move(callee), std::move(arguments), location);
}

ast::ExprPtr Parser::parseIndex(ast::ExprPtr object) {
    auto index = parseExpression();
    expect(TokenType::RBracket, "expected ']' after index");
    const SourceLocation location = object->location();
    return std::make_unique<ast::IndexExpr>(std::move(object), std::move(index), location);
}

ast::ExprPtr Parser::parseMember(ast::ExprPtr object) {
    const Token& name = expect(TokenType::Identifier, "expected member name after '.'");
    const SourceLocation location = object->location();
    return std::make_unique<ast::MemberExpr>(std::move(object), name.lexeme, name.location,
                                             location);
}

}  // namespace niyu
