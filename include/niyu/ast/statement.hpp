#pragma once

#include <span>
#include <utility>
#include <vector>

#include "niyu/ast/ast_node.hpp"
#include "niyu/ast/expression.hpp"

namespace niyu::ast {

/// Base class of all statements (declarations are statements too).
class Stmt : public Node {
protected:
    using Node::Node;
};

/// `expr;`
class ExprStmt final : public Stmt {
public:
    ExprStmt(ExprPtr expression, SourceLocation location)
        : Stmt(NodeKind::ExprStmt, location), expression_(std::move(expression)) {}

    [[nodiscard]] const Expr& expression() const noexcept { return *expression_; }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr expression_;
};

/// `{ stmt* }`
class BlockStmt final : public Stmt {
public:
    BlockStmt(std::vector<StmtPtr> statements, SourceLocation location)
        : Stmt(NodeKind::Block, location), statements_(std::move(statements)) {}

    [[nodiscard]] std::span<const StmtPtr> statements() const noexcept { return statements_; }
    void accept(Visitor& visitor) const override;

private:
    std::vector<StmtPtr> statements_;
};

/// `if (cond) then [else else_branch]`
/// `else if` is represented as an IfStmt stored in else_branch().
class IfStmt final : public Stmt {
public:
    /// @param else_branch may be null.
    IfStmt(ExprPtr condition, StmtPtr then_branch, StmtPtr else_branch,
           SourceLocation location)
        : Stmt(NodeKind::If, location),
          condition_(std::move(condition)),
          then_branch_(std::move(then_branch)),
          else_branch_(std::move(else_branch)) {}

    [[nodiscard]] const Expr& condition() const noexcept { return *condition_; }
    [[nodiscard]] const Stmt& then_branch() const noexcept { return *then_branch_; }
    /// Null when there is no else branch.
    [[nodiscard]] const Stmt* else_branch() const noexcept { return else_branch_.get(); }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr condition_;
    StmtPtr then_branch_;
    StmtPtr else_branch_;
};

/// `while (cond) body`
class WhileStmt final : public Stmt {
public:
    WhileStmt(ExprPtr condition, StmtPtr body, SourceLocation location)
        : Stmt(NodeKind::While, location),
          condition_(std::move(condition)), body_(std::move(body)) {}

    [[nodiscard]] const Expr& condition() const noexcept { return *condition_; }
    [[nodiscard]] const Stmt& body() const noexcept { return *body_; }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr condition_;
    StmtPtr body_;
};

/// `for (init; condition; increment) body`
/// init is a VarDecl or ExprStmt (or null); condition and increment may be null.
class ForStmt final : public Stmt {
public:
    ForStmt(StmtPtr init, ExprPtr condition, ExprPtr increment, StmtPtr body,
            SourceLocation location)
        : Stmt(NodeKind::For, location),
          init_(std::move(init)), condition_(std::move(condition)),
          increment_(std::move(increment)), body_(std::move(body)) {}

    [[nodiscard]] const Stmt* init() const noexcept { return init_.get(); }
    [[nodiscard]] const Expr* condition() const noexcept { return condition_.get(); }
    [[nodiscard]] const Expr* increment() const noexcept { return increment_.get(); }
    [[nodiscard]] const Stmt& body() const noexcept { return *body_; }
    void accept(Visitor& visitor) const override;

private:
    StmtPtr init_;
    ExprPtr condition_;
    ExprPtr increment_;
    StmtPtr body_;
};

/// `return [expr];`
class ReturnStmt final : public Stmt {
public:
    /// @param value may be null (bare `return;`).
    ReturnStmt(ExprPtr value, SourceLocation location)
        : Stmt(NodeKind::Return, location), value_(std::move(value)) {}

    /// Null for a bare return.
    [[nodiscard]] const Expr* value() const noexcept { return value_.get(); }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr value_;
};

/// `break;`
class BreakStmt final : public Stmt {
public:
    explicit BreakStmt(SourceLocation location) : Stmt(NodeKind::Break, location) {}
    void accept(Visitor& visitor) const override;
};

/// `continue;`
class ContinueStmt final : public Stmt {
public:
    explicit ContinueStmt(SourceLocation location) : Stmt(NodeKind::Continue, location) {}
    void accept(Visitor& visitor) const override;
};

}  // namespace niyu::ast