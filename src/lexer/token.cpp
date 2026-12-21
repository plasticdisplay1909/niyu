#include "niyu/lexer/token.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <optional>
#include <string_view>

namespace niyu {
    namespace {
        struct TokenInfo {
            const char* name;       // Human readable format
            const char* text;       // Fixed source code spelling
        };

        // Number of valid token category
        constexpr std::size_t kTokenCount = static_cast <std::size_t>(TokenType::Count);


        // Token table
        // Maps token type to name and source spelling
        // Must follow same order as token_type.hpp
        constexpr std::array kTokenInfo = {
            // Keywords.
            TokenInfo{"KwLet", "let"},
            TokenInfo{"KwFn", "fn"},
            TokenInfo{"KwReturn", "return"},
            TokenInfo{"KwIf", "if"},
            TokenInfo{"KwElse", "else"},
            TokenInfo{"KwWhile", "while"},
            TokenInfo{"KwFor", "for"},
            TokenInfo{"KwBreak", "break"},
            TokenInfo{"KwContinue", "continue"},
            TokenInfo{"KwTrue", "true"},
            TokenInfo{"KwFalse", "false"},
            TokenInfo{"KwInt", "int"},
            TokenInfo{"KwFloat", "float"},
            TokenInfo{"KwBool", "bool"},
            TokenInfo{"KwString", "string"},
            TokenInfo{"KwChar", "char"},
            TokenInfo{"KwVoid", "void"},

            // Operators.
            TokenInfo{"Plus", "+"},
            TokenInfo{"Minus", "-"},
            TokenInfo{"Star", "*"},
            TokenInfo{"Slash", "/"},
            TokenInfo{"Percent", "%"},

            TokenInfo{"EqualEqual", "=="},
            TokenInfo{"BangEqual", "!="},
            TokenInfo{"Less", "<"},
            TokenInfo{"LessEqual", "<="},
            TokenInfo{"Greater", ">"},
            TokenInfo{"GreaterEqual", ">="},

            TokenInfo{"AmpAmp", "&&"},
            TokenInfo{"PipePipe", "||"},
            TokenInfo{"Bang", "!"},

            TokenInfo{"Assign", "="},
            TokenInfo{"PlusAssign", "+="},
            TokenInfo{"MinusAssign", "-="},
            TokenInfo{"StarAssign", "*="},
            TokenInfo{"SlashAssign", "/="},
            TokenInfo{"PercentAssign", "%="},

            TokenInfo{"Arrow", "->"},

            // Punctuation and delimiters.
            TokenInfo{"LParen", "("},
            TokenInfo{"RParen", ")"},
            TokenInfo{"LBrace", "{"},
            TokenInfo{"RBrace", "}"},
            TokenInfo{"LBracket", "["},
            TokenInfo{"RBracket", "]"},
            TokenInfo{"Comma", ","},
            TokenInfo{"Semicolon", ";"},
            TokenInfo{"Colon", ":"},
            TokenInfo{"Dot", "."},

            // Identifiers and literals.
            TokenInfo{"Identifier", ""},
            TokenInfo{"IntLiteral", ""},
            TokenInfo{"FloatLiteral", ""},
            TokenInfo{"StringLiteral", ""},
            TokenInfo{"CharLiteral", ""},

            // Special lexer tokens.
            TokenInfo{"EndOfFile", ""},
            TokenInfo{"Error", ""}
        };

        // Ensure the table contains exactly one entry for every valid TokenType. 
        // Count itself is not a real token.
        static_assert(kTokenInfo.size() == kTokenCount, "TokenInfo table must match the TokenType.");

        

        //  ---------------------------         Token   Type            ---------------------------------------------
        const TokenInfo* info_for(TokenType t) noexcept{
            const auto index=static_cast<std::size_t>(t);

            // Ensure index is within bound of array
            return index < kTokenCount ? &kTokenInfo[index] : nullptr;
        }
    }
    
    // Return human-readable name of token type
    const char* to_string(TokenType type) noexcept {
        const TokenInfo* info=info_for(type);
        return info ? info->name : "Unknown";
    }

    // Fixed textual representation of token type
    std::string_view token_text(TokenType type) noexcept {
        const TokenInfo* info = info_for(type);
        return info ? std::string_view(info->text) : std::string_view();
    }

    // Search for reserved keyword and return it's corresponding type
    std::optional<TokenType> keyword_lookup(std::string_view text) noexcept {
        // Range containing keyword token type
        const auto first = static_cast<std::size_t>(TokenType::KwLet);
        const auto last = static_cast<std::size_t>(TokenType::KwVoid);

        for (std::size_t i=first; i<=last;i++) {
            if (text==kTokenInfo[i].text) return static_cast<TokenType>(i);
        }

        // No match found
        return std::nullopt;
    }

    std::string Token::to_string() const {
        return std::string(niyu::to_string(type)) + "('" + lexeme + "') @" +std::to_string(location.line) + ":" + std::to_string(location.column);
    }
}
