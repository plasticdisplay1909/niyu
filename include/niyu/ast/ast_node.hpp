#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "niyu/lexer/token.hpp"  // niyu::SourceLocation

namespace niyu::ast {

class Visitor;

// Expressions
class Expr;
class LiteralExpr;
class IdentifierExpr;
class UnaryExpr;
class BinaryExpr;
class AssignExpr;
class CallExpr;
class IndexExpr;
class MemberExpr;
class ArrayLiteralExpr;

// Statements
class Stmt;
class ExprStmt;
class BlockStmt;
class IfStmt;
class WhileStmt;
class ForStmt;
class ReturnStmt;
class BreakStmt;
class ContinueStmt;

// Declarations (a Decl is a Stmt, so it may appear in blocks and for-initialisers)
class Decl;
class VarDecl;
class FunctionDecl;

class Program;

/// Owning handles. Children are immutable once constructed.
using ExprPtr = std::unique_ptr<const Expr>;
using StmtPtr = std::unique_ptr<const Stmt>;
using DeclPtr = std::unique_ptr<const Decl>;

/// Discriminator for every concrete AST node.
enum class NodeKind : std::uint8_t {
    Literal,
    Identifier,
    Unary,
    Binary,
    Assign,
    Call,
    Index,
    Member,
    ArrayLiteral,
    ExprStmt,
    Block,
    If,
    While,
    For,
    Return,
    Break,
    Continue,
    VarDecl,
    FunctionDecl,
    Program,
};

[[nodiscard]] constexpr std::string_view to_string(NodeKind kind) noexcept {
    switch (kind) {
        case NodeKind::Literal:      return "Literal";
        case NodeKind::Identifier:   return "Identifier";
        case NodeKind::Unary:        return "Unary";
        case NodeKind::Binary:       return "Binary";
        case NodeKind::Assign:       return "Assign";
        case NodeKind::Call:         return "Call";
        case NodeKind::Index:        return "Index";
        case NodeKind::Member:       return "Member";
        case NodeKind::ArrayLiteral: return "ArrayLiteral";
        case NodeKind::ExprStmt:     return "ExprStmt";
        case NodeKind::Block:        return "Block";
        case NodeKind::If:           return "If";
        case NodeKind::While:        return "While";
        case NodeKind::For:          return "For";
        case NodeKind::Return:       return "Return";
        case NodeKind::Break:        return "Break";
        case NodeKind::Continue:     return "Continue";
        case NodeKind::VarDecl:      return "VarDecl";
        case NodeKind::FunctionDecl: return "FunctionDecl";
        case NodeKind::Program:      return "Program";
    }
    return "Unknown";
}

/// Root of the AST hierarchy.
///
/// Nodes are immutable, non-copyable and non-movable; ownership is expressed
/// through std::unique_ptr<const T>. Every node records the SourceLocation of
/// its first token.
class Node {
public:
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;
    virtual ~Node() = default;

    [[nodiscard]] NodeKind kind() const noexcept { return kind_; }
    [[nodiscard]] const SourceLocation& location() const noexcept { return location_; }

    /// Double-dispatches to the matching Visitor::visit overload.
    virtual void accept(Visitor& visitor) const = 0;

protected:
    Node(NodeKind kind, SourceLocation location) noexcept
        : kind_(kind), location_(location) {}

private:
    NodeKind kind_;
    SourceLocation location_;
};

}  // namespace niyu::ast
