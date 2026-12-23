#pragma once
#include <vector>

#include "niyu/semantic/semantic_error.hpp"
#include "niyu/semantic/symbol.hpp"

namespace niyu::semantic {

// PROPOSAL: operator enums local to semantic. The analyzer maps the AST's
// operator representation onto these once the real AST is known.
enum class BinaryOp { Add, Sub, Mul, Div, Mod, Eq, Ne, Lt, Le, Gt, Ge, And, Or };
enum class UnaryOp { Neg, Not };

const char* toString(BinaryOp op);
const char* toString(UnaryOp op);

// Stateless type rules. Every check returns Type::Error / false on failure
// after reporting to the sink. Operands that are already Error are skipped
// silently so one mistake yields one diagnostic.
//
// Assumed rules (pending spec): implicit int->float only; '+' also joins
// strings; ==/!= need identical types (or two numerics); ordering needs
// numerics; &&, ||, ! and conditions need bool; '%' needs int.
class TypeChecker {
public:
    explicit TypeChecker(DiagnosticSink& sink) : sink_(sink) {}

    // Pure query, reports nothing.
    static bool isAssignable(Type target, Type value);

    Type checkBinary(BinaryOp op, Type lhs, Type rhs, SourceLoc loc);
    Type checkUnary(UnaryOp op, Type operand, SourceLoc loc);
    bool checkAssignment(Type target, Type value, SourceLoc loc);
    bool checkCondition(Type type, SourceLoc loc);
    // `fn` must be a function symbol.
    bool checkCall(const Symbol& fn, const std::vector<Type>& args,
                   SourceLoc loc);
    // hasValue=false means a bare `return`.
    bool checkReturn(Type expected, bool hasValue, Type actual, SourceLoc loc);

private:
    bool rejectVoidOrError(Type t, SourceLoc loc, bool& isError);
    DiagnosticSink& sink_;
};

}  // namespace niyu::semantic
