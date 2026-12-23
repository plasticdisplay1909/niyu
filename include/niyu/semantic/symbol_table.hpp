#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "niyu/semantic/symbol.hpp"

namespace niyu::semantic {

// Stack of lexical scopes. Index 0 is the global scope and always exists.
// Pointers returned by lookup remain valid until their scope is exited.
class SymbolTable {
public:
    SymbolTable();

    void enterScope();
    // Returns false (and does nothing) if only the global scope remains.
    bool exitScope();

    // Declares in the current scope. Returns false if the name already
    // exists in that same scope (shadowing outer scopes is allowed).
    bool declare(Symbol symbol);

    // Innermost-to-outermost lookup; nullptr if not found.
    const Symbol* lookup(const std::string& name) const;
    // Current scope only; nullptr if not found.
    const Symbol* lookupCurrentScope(const std::string& name) const;

    // 0 = global scope.
    std::size_t depth() const { return scopes_.size() - 1; }
    bool isGlobalScope() const { return scopes_.size() == 1; }

private:
    using Scope = std::unordered_map<std::string, Symbol>;
    std::vector<Scope> scopes_;
};

}  // namespace niyu::semantic
