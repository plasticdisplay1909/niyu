#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace niyu::semantic {

// PROPOSAL: replace with the Lexer/AST location type once confirmed.
struct SourceLoc {
    std::size_t line = 0;
    std::size_t column = 0;
};

// PROPOSAL: provisional primitive set, pending the approved type system.
enum class TypeKind { Int, Float, Bool, String, Void, Error };

class Type {
public:
    constexpr Type() = default;
    constexpr explicit Type(TypeKind k) : kind_(k) {}

    constexpr TypeKind kind() const { return kind_; }
    constexpr bool isNumeric() const {
        return kind_ == TypeKind::Int || kind_ == TypeKind::Float;
    }
    constexpr bool isError() const { return kind_ == TypeKind::Error; }
    constexpr bool operator==(const Type& o) const { return kind_ == o.kind_; }
    constexpr bool operator!=(const Type& o) const { return kind_ != o.kind_; }

    std::string toString() const;

private:
    TypeKind kind_ = TypeKind::Error;
};

enum class SymbolKind { Variable, Parameter, Function };

// Variable/Parameter: `type` is the value type.
// Function: `type` is the return type and `paramTypes` the parameters.
struct Symbol {
    std::string name;
    SymbolKind kind = SymbolKind::Variable;
    Type type;
    SourceLoc loc;
    bool isMutable = true;
    std::vector<Type> paramTypes;

    bool isFunction() const { return kind == SymbolKind::Function; }
    std::size_t arity() const { return paramTypes.size(); }
    // e.g. "(int, float) -> bool" for functions, "int" otherwise.
    std::string describe() const;

    static Symbol makeVariable(std::string name, Type type, SourceLoc loc,
                               bool isMutable = true);
    static Symbol makeParameter(std::string name, Type type, SourceLoc loc);
    static Symbol makeFunction(std::string name, Type returnType,
                               std::vector<Type> paramTypes, SourceLoc loc);
};

const char* toString(SymbolKind kind);

}  // namespace niyu::semantic
