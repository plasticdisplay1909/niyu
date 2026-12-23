#pragma once

#include <string>

#include "niyu/lexer/token.hpp"

namespace niyu {

struct ParserError {
    std::string message;
    SourceLocation location;
    std::string found;  // lexeme of the offending token; empty at end of file
};

}  // namespace niyu
