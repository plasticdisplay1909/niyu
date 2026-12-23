#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "niyu/lexer/token.hpp"

namespace niyu {

// One lexical error. Every Error token has a matching diagnostic.
struct LexDiagnostic {
    SourceLocation location;
    std::string message;
};

// Converts source text into tokens. Never throws on bad input:
// lexical errors become TokenType::Error tokens plus diagnostics.
// After the end of input, next_token() keeps returning EndOfFile.
class Lexer {
public:
    explicit Lexer(std::string source);

    // Next token; skips whitespace and comments.
    Token next_token();

    // Remaining tokens, ending with (and including) EndOfFile.
    std::vector<Token> tokenize();

    const std::vector<LexDiagnostic>& diagnostics() const noexcept {
        return diagnostics_;
    }
    bool has_errors() const noexcept { return !diagnostics_.empty(); }

private:
    bool at_end() const noexcept { return pos_ >= source_.size(); }
    char peek() const noexcept;
    char peek_at(std::size_t offset) const noexcept;
    char advance() noexcept;
    bool match(char expected) noexcept;

    std::optional<Token> skip_trivia();
    Token identifier();
    Token number();
    Token string_literal();
    Token char_literal();
    Token invalid_character(char c);

    Token make_token(TokenType type) const;
    Token error_token(const std::string& message);
    void report(SourceLocation where, const std::string& message);

    std::string source_;
    std::size_t pos_ = 0;
    std::uint32_t line_ = 1;
    std::uint32_t column_ = 1;

    std::size_t start_ = 0;        // start offset of the current token
    SourceLocation start_loc_;     // start location of the current token
    std::vector<LexDiagnostic> diagnostics_;
};

}  // namespace niyu
