#include <iostream>

#include "niyu/semantic/type_checker.hpp"

using namespace niyu::semantic;

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            ++g_failures;                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << " FAILED: "     \
                      << #cond << std::endl;                            \
        }                                                               \
    } while (0)

static const Type I(TypeKind::Int), F(TypeKind::Float), B(TypeKind::Bool),
    S(TypeKind::String), V(TypeKind::Void), E(TypeKind::Error);
static const SourceLoc L{1, 1};

static void testAssignable() {
    CHECK(TypeChecker::isAssignable(I, I));
    CHECK(TypeChecker::isAssignable(F, I));
    CHECK(!TypeChecker::isAssignable(I, F));
    CHECK(!TypeChecker::isAssignable(B, I));
    CHECK(!TypeChecker::isAssignable(V, V));
    CHECK(!TypeChecker::isAssignable(E, I));
}

static void testArithmetic() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkBinary(BinaryOp::Add, I, I, L) == I);
    CHECK(c.checkBinary(BinaryOp::Mul, I, F, L) == F);
    CHECK(c.checkBinary(BinaryOp::Div, F, F, L) == F);
    CHECK(c.checkBinary(BinaryOp::Add, S, S, L) == S);
    CHECK(c.checkBinary(BinaryOp::Mod, I, I, L) == I);
    CHECK(!d.hasErrors());
    CHECK(c.checkBinary(BinaryOp::Sub, S, I, L).isError());
    CHECK(c.checkBinary(BinaryOp::Add, B, B, L).isError());
    CHECK(c.checkBinary(BinaryOp::Mod, F, I, L).isError());
    CHECK(d.count() == 3);
    CHECK(d.contains(SemanticErrorCode::InvalidOperandType));
}

static void testComparisonAndLogic() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkBinary(BinaryOp::Lt, I, F, L) == B);
    CHECK(c.checkBinary(BinaryOp::Eq, S, S, L) == B);
    CHECK(c.checkBinary(BinaryOp::Ne, B, B, L) == B);
    CHECK(c.checkBinary(BinaryOp::Eq, I, F, L) == B);
    CHECK(c.checkBinary(BinaryOp::And, B, B, L) == B);
    CHECK(c.checkBinary(BinaryOp::Or, B, B, L) == B);
    CHECK(!d.hasErrors());
    CHECK(c.checkBinary(BinaryOp::Lt, S, S, L).isError());
    CHECK(c.checkBinary(BinaryOp::Eq, I, B, L).isError());
    CHECK(c.checkBinary(BinaryOp::And, I, B, L).isError());
    CHECK(d.count() == 3);
}

static void testErrorSuppressionAndVoid() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkBinary(BinaryOp::Add, E, I, L).isError());
    CHECK(!d.hasErrors());  // cascading error suppressed
    CHECK(c.checkBinary(BinaryOp::Add, V, I, L).isError());
    CHECK(d.contains(SemanticErrorCode::VoidValueUsed));
}

static void testUnary() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkUnary(UnaryOp::Neg, I, L) == I);
    CHECK(c.checkUnary(UnaryOp::Neg, F, L) == F);
    CHECK(c.checkUnary(UnaryOp::Not, B, L) == B);
    CHECK(!d.hasErrors());
    CHECK(c.checkUnary(UnaryOp::Not, I, L).isError());
    CHECK(c.checkUnary(UnaryOp::Neg, S, L).isError());
    CHECK(d.count() == 2);
}

static void testAssignmentAndCondition() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkAssignment(I, I, L));
    CHECK(c.checkAssignment(F, I, L));
    CHECK(!d.hasErrors());
    CHECK(!c.checkAssignment(I, F, L));
    CHECK(d.contains(SemanticErrorCode::TypeMismatch));
    CHECK(!c.checkAssignment(I, E, L));
    CHECK(d.count() == 1);
    CHECK(c.checkCondition(B, L));
    CHECK(!c.checkCondition(I, L));
    CHECK(d.contains(SemanticErrorCode::NonBooleanCondition));
}

static void testCalls() {
    DiagnosticSink d;
    TypeChecker c(d);
    Symbol f = Symbol::makeFunction("f", I, {I, F}, L);
    CHECK(c.checkCall(f, {I, F}, L));
    CHECK(c.checkCall(f, {I, I}, L));  // int -> float promotion
    CHECK(!d.hasErrors());
    CHECK(!c.checkCall(f, {I}, L));
    CHECK(d.contains(SemanticErrorCode::ArgumentCountMismatch));
    CHECK(!c.checkCall(f, {B, F}, L));
    CHECK(d.contains(SemanticErrorCode::ArgumentTypeMismatch));
    CHECK(!c.checkCall(f, {V, F}, L));
    CHECK(d.contains(SemanticErrorCode::VoidValueUsed));
    Symbol v = Symbol::makeVariable("x", I, L);
    CHECK(!c.checkCall(v, {}, L));
    CHECK(d.contains(SemanticErrorCode::NotAFunction));
}

static void testReturns() {
    DiagnosticSink d;
    TypeChecker c(d);
    CHECK(c.checkReturn(I, true, I, L));
    CHECK(c.checkReturn(F, true, I, L));
    CHECK(c.checkReturn(V, false, V, L));
    CHECK(!d.hasErrors());
    CHECK(!c.checkReturn(I, true, S, L));
    CHECK(d.contains(SemanticErrorCode::ReturnTypeMismatch));
    CHECK(!c.checkReturn(I, false, V, L));
    CHECK(d.contains(SemanticErrorCode::MissingReturnValue));
    CHECK(!c.checkReturn(V, true, I, L));
    CHECK(!c.checkReturn(I, true, V, L));
    CHECK(d.contains(SemanticErrorCode::VoidValueUsed));
    const std::size_t n = d.count();
    CHECK(!c.checkReturn(I, true, E, L));
    CHECK(d.count() == n);  // error operand suppressed
}

int main() {
    testAssignable();
    testArithmetic();
    testComparisonAndLogic();
    testErrorSuppressionAndVoid();
    testUnary();
    testAssignmentAndCondition();
    testCalls();
    testReturns();
    if (g_failures == 0) {
        std::cout << "test_type_checker: all tests passed" << std::endl;
        return 0;
    }
    std::cerr << "test_type_checker: " << g_failures << " failure(s)"
              << std::endl;
    return 1;
}
