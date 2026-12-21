#include "niyu/lexer/lexer.hpp"

#include <utility>

namespace niyu {
    namespace{
        // Control charecters
        constexpr char kNul = static_cast<char>(0);                 // Null char to indicate End of input
        constexpr char kTab = static_cast<char>(9);                 // Horizontal tab
        constexpr char kNewline = static_cast<char>(10);            // New Line char
        constexpr char kVTab = static_cast<char>(11);               // Vertical tab char
        constexpr char kFormFeed = static_cast<char>(12);           // Form feed char
        constexpr char kCarriageReturn = static_cast<char>(13);     // Cairrage return char
        constexpr char kBackslash = static_cast<char>(92);          // Escape sequence
        constexpr char kSingleQuote = static_cast<char>(39);        // Single and Double quote
        constexpr char kDoubleQuote = static_cast<char>(34);


        // Check whether char is a digit
        bool is_digit(char c) noexcept {
            return c>='0' && c<='9';
        }

        // Checks whether a character is valid at the beginning of an identifier.
        bool can_begin_identifier(char c) noexcept {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        }

        // Checks whether a character is valid within an identifier.
        bool can_continue_identifier(char c) noexcept {
            return can_begin_identifier(c) || is_digit(c);
        }

        // Check whether charecter is whitespace
        // These char are ignored by lexer during tokenization
        bool is_space(char c) noexcept {
            return c==' ' || c==kTab || c==kNewline || c==kCarriageReturn || c==kVTab || c==kFormFeed;
        }

        // Check whether char is escape char
        // Supported : n,t,r,0,backslash,double quote and single quote
        bool is_valid_escape(char c) noexcept{
            return c=='n' || c=='t' || c=='r' || c=='0' || c==kBackslash || c==kDoubleQuote || c==kSingleQuote;
        }

        // Checks whether a byte is a UTF-8 continuation byte.
        // Continuation bytes have the binary prefix 10xxxxxx.
        bool is_continuation_byte(char c) noexcept {
            return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
        }
    }

    Lexer::Lexer(std::string source) : source_(std::move(source)) {}

    // Return current char without consuming it, null incase of no-input
    char Lexer::peek() const noexcept {return peek_at(0);}

    // Return char at specified offset from current position, null if out of bound
    // Do not modify current position
    char Lexer::peek_at(std::size_t offset) const noexcept {
        return pos_ + offset < source_.size() ? source_[pos_ + offset] : kNul;
    }

    // Consume the current char and advance to new position
    // Update line and column information as charecter are consumed
    char Lexer::advance() noexcept {
        const char c = source_[pos_];
        pos_++;

        if (c==kNewline) {
            line_++;
            column_=1;
        } else column_ ++;

        return c;
    }

    // Check whether current char match expected char
    // Consume char only when match is found
    bool Lexer::match(char expected) noexcept{
        if (at_end() || source_[pos_] != expected) return false;

        advance();
        return true;
    } 


    // Creates a token using the current token type and source location.
    // Extracts the exact source text from the token's starting position
    Token Lexer::make_token(TokenType type) const {
        return Token(type, source_.substr(start_, pos_ - start_), start_loc_);
    }

    // Add diagnostic message at specified source location
    void Lexer::report(SourceLocation loc, const std::string& msg) {
        diagnostics_.push_back({loc,msg});
    }

    
}
