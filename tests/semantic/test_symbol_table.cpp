#include <iostream>

#include "niyu/semantic/symbol_table.hpp"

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

static const Type kInt(TypeKind::Int);
static const Type kBool(TypeKind::Bool);
static const SourceLoc kLoc{1, 1};

static Symbol var(const char* n, Type t = kInt) {
    return Symbol::makeVariable(n, t, kLoc);
}

static void testGlobalDeclareAndLookup() {
    SymbolTable t;
    CHECK(t.isGlobalScope());
    CHECK(t.depth() == 0);
    CHECK(t.lookup("x") == nullptr);
    CHECK(t.declare(var("x")));
    const Symbol* s = t.lookup("x");
    CHECK(s != nullptr);
    CHECK(s && s->name == "x");
    CHECK(s && s->type == kInt);
    CHECK(s && s->kind == SymbolKind::Variable);
}

static void testDuplicateSameScope() {
    SymbolTable t;
    CHECK(t.declare(var("x")));
    CHECK(!t.declare(var("x", kBool)));
    CHECK(t.lookup("x")->type == kInt);  // original preserved
}

static void testShadowingInNestedScope() {
    SymbolTable t;
    t.declare(var("x"));
    t.enterScope();
    CHECK(t.depth() == 1);
    CHECK(t.lookup("x")->type == kInt);        // visible from outer
    CHECK(t.lookupCurrentScope("x") == nullptr);
    CHECK(t.declare(var("x", kBool)));         // shadow allowed
    CHECK(t.lookup("x")->type == kBool);
    CHECK(t.exitScope());
    CHECK(t.lookup("x")->type == kInt);        // restored
}

static void testInnerSymbolsDisappear() {
    SymbolTable t;
    t.enterScope();
    t.declare(var("tmp"));
    CHECK(t.lookup("tmp") != nullptr);
    t.exitScope();
    CHECK(t.lookup("tmp") == nullptr);
}

static void testMultiLevelNesting() {
    SymbolTable t;
    t.declare(var("a"));
    t.enterScope();
    t.declare(var("b"));
    t.enterScope();
    t.declare(var("c"));
    CHECK(t.depth() == 2);
    CHECK(t.lookup("a") && t.lookup("b") && t.lookup("c"));
    t.exitScope();
    CHECK(t.lookup("c") == nullptr);
    CHECK(t.lookup("b") != nullptr);
    t.exitScope();
    CHECK(t.lookup("b") == nullptr);
    CHECK(t.lookup("a") != nullptr);
}

static void testExitGlobalScopeRejected() {
    SymbolTable t;
    CHECK(!t.exitScope());
    CHECK(t.isGlobalScope());
    CHECK(t.declare(var("x")));  // still usable
}

static void testSiblingScopesIndependent() {
    SymbolTable t;
    t.enterScope();
    CHECK(t.declare(var("i")));
    t.exitScope();
    t.enterScope();
    CHECK(t.declare(var("i")));  // no duplicate: previous scope is gone
    t.exitScope();
}

static void testFunctionSymbol() {
    SymbolTable t;
    Symbol f = Symbol::makeFunction("add", kInt, {kInt, kInt}, kLoc);
    CHECK(t.declare(f));
    const Symbol* s = t.lookup("add");
    CHECK(s && s->isFunction());
    CHECK(s && s->arity() == 2);
    CHECK(s && s->type == kInt);
    CHECK(s && s->describe() == "(int, int) -> int");
    // A variable cannot reuse a function name in the same scope.
    CHECK(!t.declare(var("add")));
}

static void testParameterSymbol() {
    SymbolTable t;
    t.enterScope();
    Symbol p = Symbol::makeParameter("n", kInt, kLoc);
    CHECK(t.declare(p));
    CHECK(t.lookup("n")->kind == SymbolKind::Parameter);
    CHECK(std::string(toString(SymbolKind::Parameter)) == "parameter");
}

static void testTypeToString() {
    CHECK(Type(TypeKind::Int).toString() == "int");
    CHECK(Type(TypeKind::Float).toString() == "float");
    CHECK(Type(TypeKind::Bool).toString() == "bool");
    CHECK(Type(TypeKind::String).toString() == "string");
    CHECK(Type(TypeKind::Void).toString() == "void");
    CHECK(Type(TypeKind::Error).toString() == "<error>");
    CHECK(Type().isError());
    CHECK(Type(TypeKind::Float).isNumeric());
    CHECK(!Type(TypeKind::Bool).isNumeric());
}

int main() {
    testGlobalDeclareAndLookup();
    testDuplicateSameScope();
    testShadowingInNestedScope();
    testInnerSymbolsDisappear();
    testMultiLevelNesting();
    testExitGlobalScopeRejected();
    testSiblingScopesIndependent();
    testFunctionSymbol();
    testParameterSymbol();
    testTypeToString();
    if (g_failures == 0) {
        std::cout << "test_symbol_table: all tests passed" << std::endl;
        return 0;
    }
    std::cerr << "test_symbol_table: " << g_failures << " failure(s)"
              << std::endl;
    return 1;
}
