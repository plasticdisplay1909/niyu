#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "niyu/ast/ast_node.hpp"
#include "niyu/lexer/token_type.hpp"

namespace niyu::ast {

/// Base class of all expressions.
class Expr : public Node {
protected:
    using Node::Node;
};

/// Payload of a literal. Alternative order matches LiteralKind.
using LiteralValue = std::variant<std::int64_t, double, bool, std::string, char>;

enum class LiteralKind : std::uint8_t { Int, Float, Bool, String, Char };

/// `42`, `3.14`, `true`, `"text"`, `'c'`
class LiteralExpr final : public Expr {
public:
    LiteralExpr(LiteralValue value, SourceLocation location)
        : Expr(NodeKind::Literal, location), value_(std::move(value)) {}

    [[nodiscard]] const LiteralValue& value() const noexcept { return value_; }
    [[nodiscard]] LiteralKind literal_kind() const noexcept {
        return static_cast<LiteralKind>(value_.index());
    }
    void accept(Visitor& visitor) const override;

private:
    LiteralValue value_;
};

/// `name`
class IdentifierExpr final : public Expr {
public:
    IdentifierExpr(std::string name, SourceLocation location)
        : Expr(NodeKind::Identifier, location), name_(std::move(name)) {}

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    void accept(Visitor& visitor) const override;

private:
    std::string name_;
};

/// `-x`, `!x`
class UnaryExpr final : public Expr {
public:
    UnaryExpr(TokenType op, ExprPtr operand, SourceLocation location)
        : Expr(NodeKind::Unary, location), op_(op), operand_(std::move(operand)) {}

    [[nodiscard]] TokenType op() const noexcept { return op_; }
    [[nodiscard]] const Expr& operand() const noexcept { return *operand_; }
    void accept(Visitor& visitor) const override;

private:
    TokenType op_;
    ExprPtr operand_;
};

/// `lhs op rhs` for arithmetic, comparison and logical operators.
class BinaryExpr final : public Expr {
public:
    BinaryExpr(TokenType op, ExprPtr lhs, ExprPtr rhs, SourceLocation location)
        : Expr(NodeKind::Binary, location),
          op_(op), lhs_(std::move(lhs)), rhs_(std::move(rhs)) {}

    [[nodiscard]] TokenType op() const noexcept { return op_; }
    [[nodiscard]] const Expr& lhs() const noexcept { return *lhs_; }
    [[nodiscard]] const Expr& rhs() const noexcept { return *rhs_; }
    void accept(Visitor& visitor) const override;

private:
    TokenType op_;
    ExprPtr lhs_;
    ExprPtr rhs_;
};

/// `target = value` and compound forms (`+=`, `-=`, `*=`, `/=`, `%=`).
/// `op` is the assignment token (TokenType::Assign or a compound assign).
class AssignExpr final : public Expr {
public:
    AssignExpr(TokenType op, ExprPtr target, ExprPtr value, SourceLocation location)
        : Expr(NodeKind::Assign, location),
          op_(op), target_(std::move(target)), value_(std::move(value)) {}

    [[nodiscard]] TokenType op() const noexcept { return op_; }
    [[nodiscard]] const Expr& target() const noexcept { return *target_; }
    [[nodiscard]] const Expr& value() const noexcept { return *value_; }
    void accept(Visitor& visitor) const override;

private:
    TokenType op_;
    ExprPtr target_;
    ExprPtr value_;
};

/// `callee(arg, ...)`
class CallExpr final : public Expr {
public:
    CallExpr(ExprPtr callee, std::vector<ExprPtr> arguments, SourceLocation location)
        : Expr(NodeKind::Call, location),
          callee_(std::move(callee)), arguments_(std::move(arguments)) {}

    [[nodiscard]] const Expr& callee() const noexcept { return *callee_; }
    [[nodiscard]] std::span<const ExprPtr> arguments() const noexcept { return arguments_; }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr callee_;
    std::vector<ExprPtr> arguments_;
};

/// `object[index]`
class IndexExpr final : public Expr {
public:
    IndexExpr(ExprPtr object, ExprPtr index, SourceLocation location)
        : Expr(NodeKind::Index, location),
          object_(std::move(object)), index_(std::move(index)) {}

    [[nodiscard]] const Expr& object() const noexcept { return *object_; }
    [[nodiscard]] const Expr& index() const noexcept { return *index_; }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr object_;
    ExprPtr index_;
};

/// `object.member`
class MemberExpr final : public Expr {
public:
    MemberExpr(ExprPtr object, std::string member, SourceLocation member_location,
               SourceLocation location)
        : Expr(NodeKind::Member, location),
          object_(std::move(object)), member_(std::move(member)),
          member_location_(member_location) {}

    [[nodiscard]] const Expr& object() const noexcept { return *object_; }
    [[nodiscard]] const std::string& member() const noexcept { return member_; }
    [[nodiscard]] const SourceLocation& member_location() const noexcept {
        return member_location_;
    }
    void accept(Visitor& visitor) const override;

private:
    ExprPtr object_;
    std::string member_;
    SourceLocation member_location_;
};

/// `[e1, e2, ...]`
class ArrayLiteralExpr final : public Expr {
public:
    ArrayLiteralExpr(std::vector<ExprPtr> elements, SourceLocation location)
        : Expr(NodeKind::ArrayLiteral, location), elements_(std::move(elements)) {}

    [[nodiscard]] std::span<const ExprPtr> elements() const noexcept { return elements_; }
    void accept(Visitor& visitor) const override;

private:
    std::vector<ExprPtr> elements_;
};

}  // namespace niyu::ast