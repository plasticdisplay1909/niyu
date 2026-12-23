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

    // Report a lexical error and create an Error token
    Token Lexer::error_token(const std::string& msg) {
        report(start_loc_,msg);
        return make_token(TokenType::Error);
    }

    // Convert entire source program into sequence of tokens. Continue until EOF is generated
    std::vector<Token> Lexer::tokenize() {
        std::vector<Token> token;

        while (true) {
            token.push_back(next_token());
            
            if (token.back().is_eof()) break;
        }

        return token;
    }

    // Skip whitespace and comments before next meaningful token
    // SUpports both single line and multi-line comments
    // Return error if comment is not terminated properly
    std::optional<Token> Lexer::skip_trivia() {
        while (! at_end()) {
            const char c=peek();

            // Ignore white space
            if (is_space(c)) advance();

            // SKip single line comments
            else if (c=='/' && peek_at(1)=='/') {
                while (!at_end() && peek()!=kNewline) advance();
            }

            // SKip multi line
            else if (c=='/' && peek_at(1)=='*') {
                // Record beginning  for error reporting
                start_=pos_;
                start_loc_={line_,column_};

                // Consume opening
                advance(); advance();


                bool closed =false;
                
                // Search for closing
                while (!at_end()) {
                    if (peek()=='*' and peek_at(1)=='/') {
                        advance(); advance();

                        closed=true;
                        break;
                    }

                    advance();
                }

                // Report error if not closed
                if (! closed) return error_token("Unterminated block comment");
            }
            
            // Stop skipping when non-whitespace or non-comment char appear
            else break;
        }

        return std::nullopt;
    }


    // Scan and return next token of source program
    // Handles keyword, identifiers, literals, operators
    Token Lexer::next_token() {
        // Skip whitespace and comments
        if (auto error =skip_trivia()) return *error;

        // Record source location
        start_=pos_;
        start_loc_={line_,column_};


        // When no more char left -> Return EOF
        if (at_end()) return Token(TokenType::EndOfFile, "",start_loc_);

        // Consume first charecter
        const char c=advance();

        if (can_begin_identifier(c)) return identifier();
        if (is_digit(c)) return number();

        switch (c) {
            case kDoubleQuote:  return string_literal();
            case kSingleQuote:  return char_literal();
            case '(': return make_token(TokenType::LParen);
            case ')': return make_token(TokenType::RParen);
            case '{': return make_token(TokenType::LBrace);
            case '}': return make_token(TokenType::RBrace);
            case '[': return make_token(TokenType::LBracket);
            case ']': return make_token(TokenType::RBracket);
            case ',': return make_token(TokenType::Comma);
            case ';': return make_token(TokenType::Semicolon);
            case ':': return make_token(TokenType::Colon);
            case '.': return make_token(TokenType::Dot);
            case '+':
                return make_token(match('=') ? TokenType::PlusAssign : TokenType::Plus);
            case '-':
                if (match('>')) return make_token(TokenType::Arrow);
                return make_token(match('=') ? TokenType::MinusAssign : TokenType::Minus);
            case '*':
                return make_token(match('=') ? TokenType::StarAssign : TokenType::Star);
            case '/':
                return make_token(match('=') ? TokenType::SlashAssign : TokenType::Slash);
            case '%':
                return make_token(match('=') ? TokenType::PercentAssign : TokenType::Percent);
            case '=':
                return make_token(match('=') ? TokenType::EqualEqual : TokenType::Assign);
            case '!':
                return make_token(match('=') ? TokenType::BangEqual : TokenType::Bang);
            case '<':
                return make_token(match('=') ? TokenType::LessEqual : TokenType::Less);
            case '>':
                return make_token(match('=') ? TokenType::GreaterEqual : TokenType::Greater);
            case '&':
                if (match('&')) return make_token(TokenType::AmpAmp);
                return error_token("unexpected '&' (did you mean '&&'?)");
            case '|':
                if (match('|')) return make_token(TokenType::PipePipe);
                return error_token("unexpected '|' (did you mean '||'?)");
            default:
                return invalid_character(c);
        }
    }

    // Scans an identifier and checks whether it is a reserved keyword.
    // Returns the corresponding keyword token when a match is found.
    Token Lexer::identifier() {
        // Continue while valid identifier char
        while (can_continue_identifier(peek())) advance();

        // Extract complete identifer text
        const std::string text = source_.substr(start_, pos_ - start_);

        // Check whether identifier matches a keyword
        if (const auto keyword = keyword_lookup(text)) {
            return make_token(*keyword);
        }

        return make_token(TokenType::Identifier);
    }


    // Scan a numeric literal, supports decimal fraction and scientific notation
    Token Lexer::number() {
        // Consume integer portion
        while(is_digit(peek())) advance();
        bool is_float=false;


        // Check if decimal point is followed by atleast one digit
        if (peek()=='.' && is_digit(peek_at(1))) {
            is_float=true;
            advance();

            // Consume fractional portion
            while (is_digit(peek())) advance();
        }

        // Check for scientific notation
        if (peek()=='e' || peek()=='E') {
            // Determine whether exponent contain explicit sign
            const bool signed_exp = (peek_at(1) =='+' || peek_at(1)=='-');

            // Determine position of first exponent digit
            const std::size_t digit_offset = signed_exp ? 2:1;

            // Verify exponent contain atleast one digit
            if (is_digit(peek_at(digit_offset))) {
                is_float=true;
                
                
                for (std::size_t i=0;i<digit_offset;i++) advance();
                while(is_digit(peek())) advance();
            } else {
                // Consume malformed exponent portion   
                for (std::size_t i=0;i<digit_offset;i++) advance();

                return error_token("Malformed exponent in number literal");
            }
        }
    
        // Detect invalid alphabetic suffix to number literals
        if(can_begin_identifier(peek())) {
            while (can_continue_identifier(peek())) advance();

            return error_token("Invalid suffix on number literal");
        }

        // Return appropriate integer of floating point token
        return make_token(is_float ? TokenType::FloatLiteral : TokenType::IntLiteral);
    }


    // Scan string literal in double quotes
    // Validated escape sequence and report unterminated/malformed strings
    Token Lexer::string_literal() {
        bool bad_escape=false;

        // Continue until closing quote, newline or EOF
        while (!at_end() && peek()!=kDoubleQuote && peek()!=kNewline) {

            // Calidate  escape sequence beginning in backslash
            if (peek()==kBackslash) {
                // Record location of escape
                const SourceLocation escape_loc{line_,column_};

                advance();

                // An escape sequence cannot continue beyond newline or EOF
                if (at_end() || peek()==kNewline) break;

                // Report unsupported sequence
                if(!is_valid_escape(peek())) {
                    report(escape_loc, "Invalid escape sequence in string literal");
                    bad_escape=true;
                }
            }

            advance();
        }

        // Error is closing quotes are absent
        if (at_end() || peek()==kNewline) {
            return error_token("Unterminated string literal");
        }

        // Consume closing quotes
        advance();

        // Return error if invalid escape
        return make_token(bad_escape ? TokenType::Error : TokenType::StringLiteral);
    }

    // Scans a character literal enclosed in single quotation marks.
    // Checks for empty literals, multiple characters and invalid escapes.
    Token Lexer::char_literal() {

        // Check for an unterminated character literal.
        if (at_end() || peek() == kNewline) {
            return error_token("Unterminated character literal");
        }

        // Detect an empty character literal.
        if (peek() == kSingleQuote) {
            advance();
            return error_token("Empty character literal");
        }

        bool bad_escape = false;

        // Validate an escape sequence if the character begins with a backslash.
        if (peek() == kBackslash) {

            // Record the location of the escape sequence.
            const SourceLocation escape_loc{line_, column_};

            advance();

            // Check whether the escape sequence is incomplete.
            if (at_end() || peek() == kNewline) {
                return error_token("Unterminated character literal");
            }

            // Report unsupported escape characters.
            if (!is_valid_escape(peek())) {
                report(escape_loc, "Invalid escape sequence in character literal");
                bad_escape = true;
            }
        }

        // Consume the character itself or the character following an escape.
        advance();

        // Ensure that the character literal contains exactly one character.
        if (peek() != kSingleQuote) {

            // Consume additional characters until a closing quote or newline.
            while (!at_end() && peek() != kNewline && peek() != kSingleQuote) {
                advance();
            }

            // Report an error if additional characters were found.
            if (peek() == kSingleQuote) {
                advance();
                return error_token("Character literal contains more than one character");
            }

            return error_token("Unterminated character literal");
        }

        // Consume the closing quotation mark.
        advance();

        // Return an Error token if the escape sequence was invalid.
        return make_token(bad_escape ? TokenType::Error : TokenType::CharLiteral);
    }

    Token Lexer::invalid_character(char c) {
        // Keep a multi-byte UTF-8 character together as one error token.
        while (is_continuation_byte(peek())) advance();

        const auto code = static_cast<unsigned char>(c);
        if (code >= 32 && code < 127) {
            return error_token(std::string("unexpected character '") + c + "'");
        }
        return error_token("unexpected character (code " + std::to_string(code) + ")");
    }
}
