# Semantic Analysis

Status: symbol table, diagnostics and type rules implemented. The analyzer
(AST traversal) is pending Member 3's AST headers.

## Modules
| Module | Role |
|---|---|
| `symbol` | `Type`, `SourceLoc`, `Symbol` (variable, parameter, function). |
| `symbol_table` | Stack of scopes. Inner declarations shadow outer ones, and duplicates are rejected only within the same scope. |
| `semantic_error` | `SemanticError` with a code, message and location, plus `DiagnosticSink`, which collects all errors without exceptions. |
| `type_checker` | Stateless type rules for operators, assignment, conditions, calls and returns. It reports to the sink. |
| `semantic_analyzer` (pending) | Walks the AST, manages scopes and calls `TypeChecker`. |

## Data flow
AST -> SemanticAnalyzer -> (SymbolTable, TypeChecker) -> DiagnosticSink

## Rules (provisional, pending spec approval)
- Implicit conversion: int to float only.
- `+` on numbers or two strings. `-`, `*`, `/` on numbers. `%` on int only.
- `==` and `!=` on identical types or two numerics. `<`, `<=`, `>`, `>=` on numerics.
- `&&`, `||`, `!` and conditions require `bool`.
- Void values cannot be used in expressions.

## Error handling
Errors with an Error type do not trigger further diagnostics, so one mistake
produces one message. Format: `line:column: error: message`.

## Pending decisions
- Final `Type` and `SourceLoc` definitions, shared with the AST and Lexer.
- Operator mapping from AST to `BinaryOp` and `UnaryOp`.
- Rules for function overloading, nested functions and missing-return analysis.
