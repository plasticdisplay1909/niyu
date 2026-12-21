#pragma once

#include "niyu/ast/ast_node.hpp"

namespace niyu::ast {

/// Visitor over all concrete AST nodes.
///
/// Implementations (semantic analysis, printer, code generation) override every
/// overload. Results are returned through visitor state; traversal into children
/// is the visitor's responsibility (call child->accept(*this)).
class Visitor {
public:
    Visitor() = default;
    Visitor(const Visitor&) = default;
    Visitor& operator=(const Visitor&) = default;
    virtual ~Visitor() = default;

    // Expressions
    virtual void visit(const LiteralExpr&) = 0;
    virtual void visit(const IdentifierExpr&) = 0;
    virtual void visit(const UnaryExpr&) = 0;
    virtual void visit(const BinaryExpr&) = 0;
    virtual void visit(const AssignExpr&) = 0;
    virtual void visit(const CallExpr&) = 0;
    virtual void visit(const IndexExpr&) = 0;
    virtual void visit(const MemberExpr&) = 0;
    virtual void visit(const ArrayLiteralExpr&) = 0;

    // Statements
    virtual void visit(const ExprStmt&) = 0;
    virtual void visit(const BlockStmt&) = 0;
    virtual void visit(const IfStmt&) = 0;
    virtual void visit(const WhileStmt&) = 0;
    virtual void visit(const ForStmt&) = 0;
    virtual void visit(const ReturnStmt&) = 0;
    virtual void visit(const BreakStmt&) = 0;
    virtual void visit(const ContinueStmt&) = 0;

    // Declarations
    virtual void visit(const VarDecl&) = 0;
    virtual void visit(const FunctionDecl&) = 0;

    // Root
    virtual void visit(const Program&) = 0;
};

}  // namespace niyu::ast
