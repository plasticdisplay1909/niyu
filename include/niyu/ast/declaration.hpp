#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "niyu/ast/ast_node.hpp"
#include "niyu/ast/statement.hpp"

namespace niyu::ast {

/// Built-in type kinds. Extend (e.g. with Array) when the spec confirms them.
enum class TypeKind : std::uint8_t { Int, Float, Bool, String, Char, Void };

[[nodiscard]] constexpr std::string_view to_string(TypeKind kind) noexcept {
    switch (kind) {
        case TypeKind::Int:    return "int";
        case TypeKind::Float:  return "float";
        case TypeKind::Bool:   return "bool";
        case TypeKind::String: return "string";
        case TypeKind::Char:   return "char";
        case TypeKind::Void:   return "void";
    }
    return "unknown";
}

/// A written type annotation. Value type; kept as a struct so array element
/// types can be added later without changing declaration interfaces.
struct TypeRef {
    TypeKind kind;
    SourceLocation location;
};

/// A function parameter: `name: type`.
struct Param {
    std::string name;
    TypeRef type;
    SourceLocation location;
};

/// Base class of declarations. A Decl is a Stmt so it can appear in blocks
/// and as a for-initialiser.
class Decl : public Stmt {
public:
    [[nodiscard]] const std::string& name() const noexcept { return name_; }

protected:
    Decl(NodeKind kind, std::string name, SourceLocation location)
        : Stmt(kind, location), name_(std::move(name)) {}

private:
    std::string name_;
};

/// `let name [: type] [= initializer];`
class VarDecl final : public Decl {
public:
    /// @param type        absent when the type is inferred.
    /// @param initializer may be null; the parser/semantic analysis enforces
    ///                    that a declaration has a type or an initializer.
    VarDecl(std::string name, std::optional<TypeRef> type, ExprPtr initializer,
            SourceLocation location)
        : Decl(NodeKind::VarDecl, std::move(name), location),
          type_(type), initializer_(std::move(initializer)) {}

    [[nodiscard]] const std::optional<TypeRef>& type() const noexcept { return type_; }
    /// Null when there is no initializer.
    [[nodiscard]] const Expr* initializer() const noexcept { return initializer_.get(); }
    void accept(Visitor& visitor) const override;

private:
    std::optional<TypeRef> type_;
    ExprPtr initializer_;
};

/// `fn name(params) [-> type] { body }`
class FunctionDecl final : public Decl {
public:
    /// @param return_type absent when no `->` clause is written.
    FunctionDecl(std::string name, std::vector<Param> params,
                 std::optional<TypeRef> return_type,
                 std::unique_ptr<const BlockStmt> body, SourceLocation location)
        : Decl(NodeKind::FunctionDecl, std::move(name), location),
          params_(std::move(params)), return_type_(return_type),
          body_(std::move(body)) {}

    [[nodiscard]] std::span<const Param> params() const noexcept { return params_; }
    [[nodiscard]] const std::optional<TypeRef>& return_type() const noexcept {
        return return_type_;
    }
    [[nodiscard]] const BlockStmt& body() const noexcept { return *body_; }
    void accept(Visitor& visitor) const override;

private:
    std::vector<Param> params_;
    std::optional<TypeRef> return_type_;
    std::unique_ptr<const BlockStmt> body_;
};

}  // namespace niyu::ast