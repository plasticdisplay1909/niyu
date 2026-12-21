#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "niyu/lexer/token.hpp"

namespace niyu::ast {

    // Forward declaration of the visitor interface.
    class Visitor;

    // Forward declarations of expression node types.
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

    // Forward declarations of statement node types.
    class Stmt;
    class ExprStmt;
    class BlockStmt;
    class IfStmt;
    class WhileStmt;
    class ForStmt;
    class ReturnStmt;
    class BreakStmt;
    class ContinueStmt;

    // Forward declarations of declaration node types.
    class Decl;
    class VarDecl;
    class FunctionDecl;

    // Forward declaration of the root AST node.
    class Program;

    /// Owning handles for AST nodes.
    /// Children are immutable once constructed.
    using ExprPtr = std::unique_ptr<const Expr>;
    using StmtPtr = std::unique_ptr<const Stmt>;
    using DeclPtr = std::unique_ptr<const Decl>;

    /// Identifies the concrete type of an AST node.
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

    /// Returns the textual representation of an AST node kind.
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

        // Fallback for an unrecognized node kind.
        return "Unknown";
    }

    /// Abstract base class for all AST nodes.
    ///
    /// Nodes are non-copyable and non-movable.
    /// Each node stores its type and source location.
    class Node {
    public:
        // Prevent copying to preserve unique ownership.
        Node(const Node&) = delete;
        Node& operator=(const Node&) = delete;

        // Prevent moving to maintain stable node identity.
        Node(Node&&) = delete;
        Node& operator=(Node&&) = delete;

        // Ensure correct destruction through base-class pointers.
        virtual ~Node() = default;

        // Returns the concrete type of this AST node.
        [[nodiscard]] NodeKind kind() const noexcept {
            return kind_;
        }

        // Returns the source location where this node begins.
        [[nodiscard]] const SourceLocation& location() const noexcept {
            return location_;
        }

        // Accepts a visitor and dispatches to the matching visit operation.
        virtual void accept(Visitor& visitor) const = 0;

    protected:
        // Constructs an AST node with its type and source location.
        Node(NodeKind kind, SourceLocation location) noexcept
            : kind_(kind), location_(location) {}

    private:
        // Identifies the concrete AST node type.
        NodeKind kind_;

        // Stores the source position of the node's first token.
        SourceLocation location_;
    };

}
