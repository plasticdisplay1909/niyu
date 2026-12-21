#pragma once

#include <cstdint>
#include <string>
#include <utility>

#include "niyu/lexer/token_type.hpp"

namespace niyu {
    // Source location of token in input program
    // Line and column are 1- based
    struct SourceLocation {
        std::uint32_t line=1,column=1;

        // Check whether two source are identical
        friend bool operator == (const SourceLocation&, const SourceLocation&) =default;
    };

    
    // Represent a single lexial token by lexeme
    struct Token {
        TokenType type = TokenType::EndOfFile;      // Category of token

        // Exact text of token as it appear in source code
        std::string lexeme;

        // Location of first charecter of this token
        SourceLocation location;

        // Create token with default value
        Token() = default;

        // Construct token
        Token(TokenType t, std::string text, SourceLocation loc) : type(t), lexeme(std::move(text)), location(loc) {}

        // Return true if token type matches specified token type
        bool is(TokenType t) const noexcept {
            return type == t;
        }

        // Check is EOF or Error
        bool is_eof() const noexcept {
            return type == TokenType::EndOfFile;
        }

        bool is_error() const noexcept {
            return type == TokenType::Error;
        }

        // Return human readable representation of token
        std::string to_string() const;

        // Check whether two token have identical type,lexeme,location
        friend bool operator==(const Token&, const Token&) = default;
    };
}
