#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "niyu/semantic/symbol.hpp"

namespace niyu::semantic {

// PROPOSAL: error-handling convention is a collecting sink (no exceptions),
// so one run reports every error. Adapt if the project mandates otherwise.
enum class SemanticErrorCode {
    DuplicateDeclaration,
    UndeclaredIdentifier,
    NotAFunction,
    NotAVariable,
    TypeMismatch,
    InvalidAssignment,
    InvalidOperandType,
    NonBooleanCondition,
    ArgumentCountMismatch,
    ArgumentTypeMismatch,
    ReturnTypeMismatch,
    MissingReturnValue,
    ReturnOutsideFunction,
    VoidValueUsed,
    InvalidParameter
};

struct SemanticError {
    SemanticErrorCode code;
    std::string message;
    SourceLoc loc;

    // "line:column: error: message"
    std::string format() const;
};

const char* toString(SemanticErrorCode code);

class DiagnosticSink {
public:
    void report(SemanticErrorCode code, std::string message, SourceLoc loc);

    bool hasErrors() const { return !errors_.empty(); }
    std::size_t count() const { return errors_.size(); }
    const std::vector<SemanticError>& errors() const { return errors_; }
    bool contains(SemanticErrorCode code) const;
    void clear() { errors_.clear(); }

    // All errors, one per line, in report order.
    std::string formatAll() const;

private:
    std::vector<SemanticError> errors_;
};

}  // namespace niyu::semantic
