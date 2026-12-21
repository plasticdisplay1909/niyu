#pragma once

#include <string>
#include <niyu/lexer/token.hpp>

namespace niyu {
    // Represent an error encountered while parsing source code
    struct ParserError {
        // Description of parsing error
        std::string message;

        // Source position where error occured
        SourceLocation location;
        
        // Lexeme of offending token, empty at End of line
        std::string found;
    };
}