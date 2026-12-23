#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>
#include <string_view>

#include "niyu/ast/visitor.hpp"

namespace niyu::ast {

struct PrinterOptions {
    int indent_width = 2;
    bool show_locations = false;  ///< append " @line:column" to every node line
};

/// Writes an indented tree, one node per line, e.g.
///
///   Program
///     VarDecl x: int
///       Binary +
///         Literal int 1
///         Literal int 2
class AstPrinter final : public Visitor {
public:
    explicit AstPrinter(std::ostream& out, PrinterOptions options = {});

    void print(const Node& node) { node.accept(*this); }

    void visit(const LiteralExpr&) override;
    void visit(const IdentifierExpr&) override;
    void visit(const UnaryExpr&) override;
    void visit(const BinaryExpr&) override;
    void visit(const AssignExpr&) override;
    void visit(const CallExpr&) override;
    void visit(const IndexExpr&) override;
    void visit(const MemberExpr&) override;
    void visit(const ArrayLiteralExpr&) override;
    void visit(const ExprStmt&) override;
    void visit(const BlockStmt&) override;
    void visit(const IfStmt&) override;
    void visit(const WhileStmt&) override;
    void visit(const ForStmt&) override;
    void visit(const ReturnStmt&) override;
    void visit(const BreakStmt&) override;
    void visit(const ContinueStmt&) override;
    void visit(const VarDecl&) override;
    void visit(const FunctionDecl&) override;
    void visit(const Program&) override;

private:
    void begin(const Node& node, std::string_view text);
    void raw_line(std::size_t depth, std::string_view text);
    void child(const Node& node, std::string_view label = {});
    void child_opt(const Node* node, std::string_view label = {});

    std::ostream& out_;
    PrinterOptions options_;
    std::size_t depth_ = 0;
    std::string label_;
};

/// Convenience: render a node (sub)tree to a string.
[[nodiscard]] std::string to_string(const Node& node, PrinterOptions options = {});

}  // namespace niyu::ast