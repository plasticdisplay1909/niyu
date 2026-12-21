#pragma once

#include <span>
#include <utility>
#include <vector>

#include "niyu/ast/ast_node.hpp"
#include "niyu/ast/declaration.hpp"

namespace niyu::ast {

/// Root of the AST: top-level declarations only (functions and global variables).
class Program final : public Node {
public:
    Program(std::vector<DeclPtr> declarations, SourceLocation location)
        : Node(NodeKind::Program, location), declarations_(std::move(declarations)) {}

    [[nodiscard]] std::span<const DeclPtr> declarations() const noexcept {
        return declarations_;
    }
    void accept(Visitor& visitor) const override;

private:
    std::vector<DeclPtr> declarations_;
};

}  // namespace niyu::ast