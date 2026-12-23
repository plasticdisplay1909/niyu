#include <iostream>

#include "niyu/semantic/semantic_error.hpp"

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

static void testEmptySink() {
    DiagnosticSink s;
    CHECK(!s.hasErrors());
    CHECK(s.count() == 0);
    CHECK(s.errors().empty());
    CHECK(s.formatAll().empty());
    CHECK(!s.contains(SemanticErrorCode::TypeMismatch));
}

static void testReportAndFormat() {
    DiagnosticSink s;
    s.report(SemanticErrorCode::UndeclaredIdentifier,
             "undeclared identifier 'x'", SourceLoc{3, 7});
    CHECK(s.hasErrors());
    CHECK(s.count() == 1);
    const SemanticError& e = s.errors()[0];
    CHECK(e.code == SemanticErrorCode::UndeclaredIdentifier);
    CHECK(e.loc.line == 3 && e.loc.column == 7);
    CHECK(e.format() == "3:7: error: undeclared identifier 'x'");
}

static void testOrderAndContains() {
    DiagnosticSink s;
    s.report(SemanticErrorCode::DuplicateDeclaration, "dup", SourceLoc{1, 1});
    s.report(SemanticErrorCode::TypeMismatch, "mismatch", SourceLoc{2, 5});
    CHECK(s.count() == 2);
    CHECK(s.errors()[0].code == SemanticErrorCode::DuplicateDeclaration);
    CHECK(s.errors()[1].code == SemanticErrorCode::TypeMismatch);
    CHECK(s.contains(SemanticErrorCode::DuplicateDeclaration));
    CHECK(s.contains(SemanticErrorCode::TypeMismatch));
    CHECK(!s.contains(SemanticErrorCode::ReturnTypeMismatch));
}

static void testFormatAll() {
    DiagnosticSink s;
    s.report(SemanticErrorCode::TypeMismatch, "a", SourceLoc{1, 2});
    s.report(SemanticErrorCode::TypeMismatch, "b", SourceLoc{3, 4});
    const std::string nl(1, static_cast<char>(10));
    CHECK(s.formatAll() == "1:2: error: a" + nl + "3:4: error: b");
}

static void testClear() {
    DiagnosticSink s;
    s.report(SemanticErrorCode::NotAFunction, "x", SourceLoc{1, 1});
    s.clear();
    CHECK(!s.hasErrors());
    CHECK(s.count() == 0);
}

static void testCodeNames() {
    CHECK(std::string(toString(SemanticErrorCode::DuplicateDeclaration)) ==
          "DuplicateDeclaration");
    CHECK(std::string(toString(SemanticErrorCode::InvalidParameter)) ==
          "InvalidParameter");
    CHECK(std::string(toString(SemanticErrorCode::VoidValueUsed)) ==
          "VoidValueUsed");
}

int main() {
    testEmptySink();
    testReportAndFormat();
    testOrderAndContains();
    testFormatAll();
    testClear();
    testCodeNames();
    if (g_failures == 0) {
        std::cout << "test_semantic_errors: all tests passed" << std::endl;
        return 0;
    }
    std::cerr << "test_semantic_errors: " << g_failures << " failure(s)"
              << std::endl;
    return 1;
}
