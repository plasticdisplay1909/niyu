#include "niyu/semantic/semantic_error.hpp"

#include <utility>

namespace niyu::semantic {

const char* toString(SemanticErrorCode code) {
    switch (code) {
        case SemanticErrorCode::DuplicateDeclaration:  return "DuplicateDeclaration";
        case SemanticErrorCode::UndeclaredIdentifier:  return "UndeclaredIdentifier";
        case SemanticErrorCode::NotAFunction:          return "NotAFunction";
        case SemanticErrorCode::NotAVariable:          return "NotAVariable";
        case SemanticErrorCode::TypeMismatch:          return "TypeMismatch";
        case SemanticErrorCode::InvalidAssignment:     return "InvalidAssignment";
        case SemanticErrorCode::InvalidOperandType:    return "InvalidOperandType";
        case SemanticErrorCode::NonBooleanCondition:   return "NonBooleanCondition";
        case SemanticErrorCode::ArgumentCountMismatch: return "ArgumentCountMismatch";
        case SemanticErrorCode::ArgumentTypeMismatch:  return "ArgumentTypeMismatch";
        case SemanticErrorCode::ReturnTypeMismatch:    return "ReturnTypeMismatch";
        case SemanticErrorCode::MissingReturnValue:    return "MissingReturnValue";
        case SemanticErrorCode::ReturnOutsideFunction: return "ReturnOutsideFunction";
        case SemanticErrorCode::VoidValueUsed:         return "VoidValueUsed";
        case SemanticErrorCode::InvalidParameter:      return "InvalidParameter";
    }
    return "Unknown";
}

std::string SemanticError::format() const {
    return std::to_string(loc.line) + ":" + std::to_string(loc.column) +
           ": error: " + message;
}

void DiagnosticSink::report(SemanticErrorCode code, std::string message,
                            SourceLoc loc) {
    errors_.push_back(SemanticError{code, std::move(message), loc});
}

bool DiagnosticSink::contains(SemanticErrorCode code) const {
    for (const auto& e : errors_) {
        if (e.code == code) return true;
    }
    return false;
}

std::string DiagnosticSink::formatAll() const {
    std::string out;
    for (std::size_t i = 0; i < errors_.size(); ++i) {
        if (i > 0) out += static_cast<char>(10);
        out += errors_[i].format();
    }
    return out;
}

}  // namespace niyu::semantic
