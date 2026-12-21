#include "niyu/semantic/symbol.hpp"

#include <utility>

namespace niyu::semantic {

std::string Type::toString() const {
    switch (kind_) {
        case TypeKind::Int:    return "int";
        case TypeKind::Float:  return "float";
        case TypeKind::Bool:   return "bool";
        case TypeKind::String: return "string";
        case TypeKind::Void:   return "void";
        case TypeKind::Error:  return "<error>";
    }
    return "<error>";
}

const char* toString(SymbolKind kind) {
    switch (kind) {
        case SymbolKind::Variable:  return "variable";
        case SymbolKind::Parameter: return "parameter";
        case SymbolKind::Function:  return "function";
    }
    return "unknown";
}

std::string Symbol::describe() const {
    if (!isFunction()) return type.toString();
    std::string s = "(";
    for (std::size_t i = 0; i < paramTypes.size(); ++i) {
        if (i > 0) s += ", ";
        s += paramTypes[i].toString();
    }
    s += ") -> " + type.toString();
    return s;
}

Symbol Symbol::makeVariable(std::string name, Type type, SourceLoc loc,
                            bool isMutable) {
    Symbol s;
    s.name = std::move(name);
    s.kind = SymbolKind::Variable;
    s.type = type;
    s.loc = loc;
    s.isMutable = isMutable;
    return s;
}

Symbol Symbol::makeParameter(std::string name, Type type, SourceLoc loc) {
    Symbol s;
    s.name = std::move(name);
    s.kind = SymbolKind::Parameter;
    s.type = type;
    s.loc = loc;
    return s;
}

Symbol Symbol::makeFunction(std::string name, Type returnType,
                            std::vector<Type> paramTypes, SourceLoc loc) {
    Symbol s;
    s.name = std::move(name);
    s.kind = SymbolKind::Function;
    s.type = returnType;
    s.loc = loc;
    s.isMutable = false;
    s.paramTypes = std::move(paramTypes);
    return s;
}

}  // namespace niyu::semantic
