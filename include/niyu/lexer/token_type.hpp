#pragma once
#include <cstdint>
#include <optional>
#include <string_view>


namespace niyu {
//  =========================================================================================================
/*  ---------------------------         Token   Type            ---------------------------------------------
    Define all recoginzable token category
    It do not represent actual lexeme or literal value

    Token ordering must remain synchronized with lookup table implemented in token.cpp
*/
//  =========================================================================================================

enum class TokenType : std::uint8_t {
    // Keywords.
    KwLet, KwFn, KwReturn, 
    KwIf, KwElse, KwWhile, KwFor, KwBreak,KwContinue,
    KwTrue, KwFalse, 
    KwInt, KwFloat, KwBool, KwString, KwChar, KwVoid,

    // Arithmetic, comparison, logical operators.
    Plus, Minus, Star, Slash, Percent,
    EqualEqual, BangEqual, Less, LessEqual, Greater, GreaterEqual,
    AmpAmp, PipePipe, Bang,
    Assign, PlusAssign, MinusAssign, StarAssign, SlashAssign, PercentAssign,
    Arrow,

    // Punctuation.
    LParen, RParen, LBrace, RBrace, LBracket, RBracket,
    Comma, Semicolon, Colon, Dot,

    // Special token used by lexer
    EndOfFile, Error,

    // Identifier and literal category
    Identifier, IntLiteral, FloatLiteral, StringLiteral, CharLiteral,

    Count,
};


// Determine whether token type represent a reserved keyword 
// Return false for punctuation, identifier, literals, special tokens
constexpr bool is_Keyword(TokenType t) noexcept {
    switch(t) {
        case TokenType::KwLet:
        case TokenType::KwFn:
        case TokenType::KwReturn:
        case TokenType::KwIf:
        case TokenType::KwElse:
        case TokenType::KwWhile:
        case TokenType::KwFor:
        case TokenType::KwBreak:
        case TokenType::KwContinue:
        case TokenType::KwTrue:
        case TokenType::KwFalse:
        case TokenType::KwInt:
        case TokenType::KwFloat:
        case TokenType::KwBool:
        case TokenType::KwString:
        case TokenType::KwChar:
        case TokenType::KwVoid:
            return true;

        default:
            return false;
    }
}


// Return enumarator name of token type
const char* to_string(TokenType t) noexcept;


/*
    Returns the fixed source-code spelling associated with a token.

    Returns an empty string for identifiers, literals, EndOfFile
    and Error, since their lexemes are not fixed.
*/
std::string_view token_text(TokenType type) noexcept;


/*  Keyword Lookup
    Return correspoding Token type if text matches
    Return nullopt otherwise

    string_view is used to avoid copy
*/
std::optional<TokenType> keyword_lookup(std::string_view text) noexcept;
}
