#include "niyu/semantic/symbol_table.hpp"

#include <utility>

namespace niyu::semantic {

SymbolTable::SymbolTable() { scopes_.emplace_back(); }

void SymbolTable::enterScope() { scopes_.emplace_back(); }

bool SymbolTable::exitScope() {
    if (scopes_.size() <= 1) return false;
    scopes_.pop_back();
    return true;
}

bool SymbolTable::declare(Symbol symbol) {
    Scope& current = scopes_.back();
    std::string name = symbol.name;
    return current.emplace(std::move(name), std::move(symbol)).second;
}

const Symbol* SymbolTable::lookup(const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return &found->second;
    }
    return nullptr;
}

const Symbol* SymbolTable::lookupCurrentScope(const std::string& name) const {
    auto found = scopes_.back().find(name);
    return found == scopes_.back().end() ? nullptr : &found->second;
}

}  // namespace niyu::semantic
