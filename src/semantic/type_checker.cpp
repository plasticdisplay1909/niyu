#include "niyu/semantic/type_checker.hpp"

#include <string>

namespace niyu::semantic {

const char* toString(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add: return "+";
        case BinaryOp::Sub: return "-";
        case BinaryOp::Mul: return "*";
        case BinaryOp::Div: return "/";
        case BinaryOp::Mod: return "%";
        case BinaryOp::Eq:  return "==";
        case BinaryOp::Ne:  return "!=";
        case BinaryOp::Lt:  return "<";
        case BinaryOp::Le:  return "<=";
        case BinaryOp::Gt:  return ">";
        case BinaryOp::Ge:  return ">=";
        case BinaryOp::And: return "&&";
        case BinaryOp::Or:  return "||";
    }
    return "?";
}

const char* toString(UnaryOp op) {
    return op == UnaryOp::Neg ? "-" : "!";
}

bool TypeChecker::isAssignable(Type target, Type value) {
    if (target.isError() || value.isError()) return false;
    if (target == value) return target.kind() != TypeKind::Void;
    return target.kind() == TypeKind::Float && value.kind() == TypeKind::Int;
}

// Returns true if the operand is unusable; reports void misuse.
bool TypeChecker::rejectVoidOrError(Type t, SourceLoc loc, bool& isError) {
    if (t.isError()) {
        isError = true;
        return true;
    }
    if (t.kind() == TypeKind::Void) {
        sink_.report(SemanticErrorCode::VoidValueUsed,
                     "void value cannot be used in an expression", loc);
        isError = true;
        return true;
    }
    return false;
}

Type TypeChecker::checkBinary(BinaryOp op, Type lhs, Type rhs, SourceLoc loc) {
    bool bad = false;
    bool l = rejectVoidOrError(lhs, loc, bad);
    bool r = rejectVoidOrError(rhs, loc, bad);
    if (l || r) return Type(TypeKind::Error);

    auto fail = [&]() {
        sink_.report(SemanticErrorCode::InvalidOperandType,
                     std::string("operator '") + toString(op) +
                         "' cannot be applied to '" + lhs.toString() +
                         "' and '" + rhs.toString() + "'",
                     loc);
        return Type(TypeKind::Error);
    };
    const bool bothNumeric = lhs.isNumeric() && rhs.isNumeric();
    const Type numericResult(lhs.kind() == TypeKind::Float ||
                                     rhs.kind() == TypeKind::Float
                                 ? TypeKind::Float
                                 : TypeKind::Int);

    switch (op) {
        case BinaryOp::Add:
            if (lhs.kind() == TypeKind::String && rhs.kind() == TypeKind::String)
                return Type(TypeKind::String);
            return bothNumeric ? numericResult : fail();
        case BinaryOp::Sub:
        case BinaryOp::Mul:
        case BinaryOp::Div:
            return bothNumeric ? numericResult : fail();
        case BinaryOp::Mod:
            if (lhs.kind() == TypeKind::Int && rhs.kind() == TypeKind::Int)
                return Type(TypeKind::Int);
            return fail();
        case BinaryOp::Eq:
        case BinaryOp::Ne:
            return (lhs == rhs || bothNumeric) ? Type(TypeKind::Bool) : fail();
        case BinaryOp::Lt:
        case BinaryOp::Le:
        case BinaryOp::Gt:
        case BinaryOp::Ge:
            return bothNumeric ? Type(TypeKind::Bool) : fail();
        case BinaryOp::And:
        case BinaryOp::Or:
            if (lhs.kind() == TypeKind::Bool && rhs.kind() == TypeKind::Bool)
                return Type(TypeKind::Bool);
            return fail();
    }
    return fail();
}

Type TypeChecker::checkUnary(UnaryOp op, Type operand, SourceLoc loc) {
    bool bad = false;
    if (rejectVoidOrError(operand, loc, bad)) return Type(TypeKind::Error);
    if (op == UnaryOp::Neg && operand.isNumeric()) return operand;
    if (op == UnaryOp::Not && operand.kind() == TypeKind::Bool) return operand;
    sink_.report(SemanticErrorCode::InvalidOperandType,
                 std::string("operator '") + toString(op) +
                     "' cannot be applied to '" + operand.toString() + "'",
                 loc);
    return Type(TypeKind::Error);
}

bool TypeChecker::checkAssignment(Type target, Type value, SourceLoc loc) {
    bool bad = false;
    if (rejectVoidOrError(value, loc, bad) || target.isError()) return false;
    if (isAssignable(target, value)) return true;
    sink_.report(SemanticErrorCode::TypeMismatch,
                 "cannot assign '" + value.toString() + "' to '" +
                     target.toString() + "'",
                 loc);
    return false;
}

bool TypeChecker::checkCondition(Type type, SourceLoc loc) {
    bool bad = false;
    if (rejectVoidOrError(type, loc, bad)) return false;
    if (type.kind() == TypeKind::Bool) return true;
    sink_.report(SemanticErrorCode::NonBooleanCondition,
                 "condition must be 'bool', found '" + type.toString() + "'",
                 loc);
    return false;
}

bool TypeChecker::checkCall(const Symbol& fn, const std::vector<Type>& args,
                            SourceLoc loc) {
    if (!fn.isFunction()) {
        sink_.report(SemanticErrorCode::NotAFunction,
                     "'" + fn.name + "' is not a function", loc);
        return false;
    }
    if (args.size() != fn.arity()) {
        sink_.report(SemanticErrorCode::ArgumentCountMismatch,
                     "function '" + fn.name + "' expects " +
                         std::to_string(fn.arity()) + " argument(s), got " +
                         std::to_string(args.size()),
                     loc);
        return false;
    }
    bool ok = true;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i].isError()) {
            ok = false;
            continue;
        }
        if (args[i].kind() == TypeKind::Void) {
            sink_.report(SemanticErrorCode::VoidValueUsed,
                         "void value cannot be used as an argument", loc);
            ok = false;
            continue;
        }
        if (!isAssignable(fn.paramTypes[i], args[i])) {
            sink_.report(SemanticErrorCode::ArgumentTypeMismatch,
                         "argument " + std::to_string(i + 1) + " of '" +
                             fn.name + "' expects '" +
                             fn.paramTypes[i].toString() + "', got '" +
                             args[i].toString() + "'",
                         loc);
            ok = false;
        }
    }
    return ok;
}

bool TypeChecker::checkReturn(Type expected, bool hasValue, Type actual,
                              SourceLoc loc) {
    if (expected.kind() == TypeKind::Void) {
        if (!hasValue) return true;
        if (actual.isError()) return false;
        sink_.report(SemanticErrorCode::ReturnTypeMismatch,
                     "void function cannot return a value", loc);
        return false;
    }
    if (!hasValue) {
        sink_.report(SemanticErrorCode::MissingReturnValue,
                     "return requires a value of type '" +
                         expected.toString() + "'",
                     loc);
        return false;
    }
    if (actual.isError()) return false;
    if (actual.kind() == TypeKind::Void) {
        sink_.report(SemanticErrorCode::VoidValueUsed,
                     "void value cannot be returned", loc);
        return false;
    }
    if (isAssignable(expected, actual)) return true;
    sink_.report(SemanticErrorCode::ReturnTypeMismatch,
                 "cannot return '" + actual.toString() + "' from function "
                 "returning '" + expected.toString() + "'",
                 loc);
    return false;
}

}  // namespace niyu::semantic
