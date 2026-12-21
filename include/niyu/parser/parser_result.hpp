#pragma once

#include <memory>
#include <vector>

#include "niyu/ast/ast.hpp"
#include "niyu/parser/parser_error.hpp"

namespace niyu {

// The program is always populated; after errors it holds only the
// declarations that were parsed successfully.
struct ParserResult {
    std::unique_ptr<ast::Program> program;
    std::vector<ParserError> errors;

    [[nodiscard]] bool ok() const noexcept { return errors.empty(); }
};

}  // namespace niyu
