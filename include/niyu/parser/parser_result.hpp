#pragma once

#include <memory>
#include <vector>

#include "niyu/ast/program.hpp"
#include "niyu/parser/parser_error.hpp"

namespace niyu {
    // Store result of parsing of source program
    struct ParserResult {
        // AST containing successfully parsed decleration
        std::unique_ptr<ast::Program> program;

        // Collect all error during parsing
        std::vector<ParserError> errors;

        // Check if parser completed without error
        [[nodiscard]] bool ok() const noexcept {
            return errors.empty();
        }
    };
}