#include "niyu/parser/parser.hpp"

#include <memory>
#include <utility>

namespace niyu {

namespace {
const Token kEof{TokenType::EndOfFile, "", {}};
}

Parser::Parser(std::span<const Token> tokens) : tokens_(tokens) {}

ParserResult Parser::parse() {
    std::vector<ast::DeclPtr> declarations;
    const SourceLocation start = tokens_.empty() ? SourceLocation{} : tokens_.front().location;

    while (!atEnd()) {
        const std::size_t before = current_;
        try {
            declarations.push_back(parseTopLevelDeclaration());
        } catch (const ParseAbort&) {
            synchronize();
            if (current_ == before) advance();  // guarantee progress
        }
    }

    return ParserResult{std::make_unique<ast::Program>(std::move(declarations), start),
                        std::move(errors_)};
}

const Token& Parser::peek(std::size_t offset) const noexcept {
    const std::size_t i = current_ + offset;
    if (i < tokens_.size()) return tokens_[i];
    return tokens_.empty() ? kEof : tokens_.back();
}

const Token& Parser::previous() const noexcept {
    if (current_ == 0 || tokens_.empty()) return kEof;
    return tokens_[current_ - 1];
}

bool Parser::atEnd() const noexcept {
    return current_ >= tokens_.size() || tokens_[current_].is_eof();
}

bool Parser::check(TokenType type) const noexcept {
    return !atEnd() && peek().type == type;
}

const Token& Parser::advance() noexcept {
    if (!atEnd()) ++current_;
    return previous();
}

bool Parser::match(TokenType type) noexcept {
    if (!check(type)) return false;
    advance();
    return true;
}

const Token& Parser::expect(TokenType type, std::string_view message) {
    if (check(type)) return advance();
    fail(peek(), message);
}

void Parser::report(const Token& at, std::string_view message) {
    errors_.push_back(ParserError{
        at.is_error() ? "invalid token" : std::string(message),
        at.location,
        at.is_eof() ? std::string() : at.lexeme});
}

void Parser::fail(const Token& at, std::string_view message) {
    report(at, message);
    throw ParseAbort{};
}

void Parser::synchronize() noexcept {
    while (!atEnd()) {
        if (previous().is(TokenType::Semicolon)) return;
        switch (peek().type) {
            case TokenType::KwLet:
            case TokenType::KwFn:
            case TokenType::KwIf:
            case TokenType::KwWhile:
            case TokenType::KwFor:
            case TokenType::KwReturn:
            case TokenType::KwBreak:
            case TokenType::KwContinue:
                return;
            default:
                advance();
        }
    }
}

}  // namespace niyu
