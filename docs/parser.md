# NIYU Parser

## Architecture
Hand-written recursive-descent parser over a `std::span<const Token>` from the Lexer. Expressions use Pratt parsing. Public API is `niyu::Parser`; results are returned as `niyu::ParserResult`.

| File | Responsibility |
|---|---|
| `parser.cpp` | Token navigation, error reporting, synchronization, `parse()` |
| `parser_declaration.cpp` | `let`, `fn` |
| `parser_statement.cpp` | blocks, `if`, `while`, `for`, `return`, `break`, `continue`, expression statements |
| `parser_expression.cpp` | Pratt expression parser |

## Grammar coverage
- Variable: `let x: int = 1;` (type optional, inferred from initializer)
- Function: `fn f(a: int) -> int { ... }`
- Statements: block, `if`/`else`, `while`, C-style `for`, `return`, `break`, `continue`, expression statement (`;` required)
- Expressions: literals (int, float, string, char, `true`, `false`), identifiers, array literals `[1, 2, 3]`, grouping, unary, binary, assignment and compound assignment, call `f(x)`, index `a[0]`, member `s.name`

## Operator precedence (lowest to highest)
| Level | Operators | Associativity |
|---|---|---|
| 1 | `=` `+=` `-=` `*=` `/=` `%=` | right |
| 2 | `\|\|` | left |
| 3 | `&&` | left |
| 4 | `==` `!=` | left |
| 5 | `<` `<=` `>` `>=` | left |
| 6 | `+` `-` | left |
| 7 | `*` `/` `%` | left |
| 8 | unary `-` `!` | right |
| 9 | call, index, member | left |

## AST integration
Nodes are created only through the AST module's interface (Member 3). *Pending: the AST interface has not been finalized.*

## Error handling
Each error is a `ParserError { message, location, found }`. `location` is the offending token's position, and `found` is its lexeme (empty at end of file). Lexer `Error` tokens are reported as `invalid token`. Errors are collected, not thrown to callers.

## Error recovery
Panic-mode. A syntax error throws an internal `ParseAbort`, which is caught in `parse()`. `synchronize()` then skips tokens until just after a `;` or until the next statement keyword (`let`, `fn`, `if`, `while`, `for`, `return`, `break`, `continue`). `parse()` always makes progress, so it cannot loop forever. Inside blocks, recovery also stops at `}`.

## Public API
```cpp
std::vector<niyu::Token> tokens = /* lexer output, ends with EndOfFile */;
niyu::ParserResult result = niyu::Parser(tokens).parse();
if (!result.ok()) { for (auto& e : result.errors) { /* e.message, e.location */ } }
// result.program holds the successfully parsed declarations
```
The token container must outlive the `Parser`.

## Known limitations
- Errors after the first in a recovery region are suppressed rather than reported.
- No user-defined types or struct declarations.
- No bitwise operators, ternary operator or lambdas.
- Array and function types in annotations are not supported.
