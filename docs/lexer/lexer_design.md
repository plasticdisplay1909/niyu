# Lexer Design

Status: implemented, token set PROVISIONAL (not yet reconciled with the approved spec).
Owner: Member 1 (Lexer). Consumer: Member 2 (Parser).

## Responsibility
Convert NIYU source text into a stream of `Token`s. The lexer does not parse,
build an AST, or interpret literal values (the parser/semantic stage converts
lexemes to numbers and decodes string escapes).

## Files
| File | Purpose |
|---|---|
| `include/niyu/lexer/token_type.hpp` | `TokenType` enum, `is_keyword`, `token_text`, `keyword_lookup` |
| `include/niyu/lexer/token.hpp` | `SourceLocation`, `Token` |
| `include/niyu/lexer/lexer.hpp` | `Lexer`, `LexDiagnostic` |
| `src/lexer/token.cpp` | token info table, lookups, `Token::to_string` |
| `src/lexer/lexer.cpp` | scanning logic |

## Public interface
```cpp
Lexer(std::string source);
Token next_token();                 // pull one token
std::vector<Token> tokenize();      // all remaining tokens, ends with EndOfFile
const std::vector<LexDiagnostic>& diagnostics() const;
bool has_errors() const;
```
Token: `{ TokenType type; std::string lexeme; SourceLocation location; }`
Location: 1-based `line` and `column` of the token's first character.

## Contract with the Parser
- The last token is always `TokenType::EndOfFile` (empty lexeme). Further
  `next_token()` calls keep returning it.
- Lexical errors never throw. They produce a `TokenType::Error` token (lexeme =
  offending text) and one `LexDiagnostic` (location + message).
- Lexing continues after an error, so one run reports all lexical errors.
- The parser should treat an `Error` token as already reported and avoid
  emitting a second diagnostic for it.

## Algorithm
Single pass over the source, one character of lookahead (two for `//`, `/*`,
`1.5`, exponents).
1. `skip_trivia`: whitespace, `//` comments, `/* */` comments.
2. Record token start offset and location.
3. Dispatch on the first character:
   identifier/keyword, number, string, char, operator/punctuation, or invalid.
4. Operators use maximal munch (`==` before `=`, `->` before `-`).
5. Keywords are identifiers found in `keyword_lookup`.

Line/column: newline (code 10) increments the line and resets the column to 1;
every other byte (tab, CR included) advances the column by 1. Columns count bytes.

## Error cases
| Input | Result |
|---|---|
| unknown character | Error token, one per character (UTF-8 sequence kept together) |
| single `&` or `\|` | Error token |
| unterminated string (newline or EOF) | Error token up to the line end |
| invalid escape in string or char | Error token; diagnostic points at the backslash |
| empty or multi-character char literal | Error token |
| `1e`, `1e+` | Error token (malformed exponent) |
| `12abc` | Error token (invalid suffix), whole word consumed |
| unterminated `/*` | Error token starting at the comment opener |

## Provisional defaults (to confirm against the spec)
- Char literals: ASCII, one character or one escape.
- Escapes: `n t r 0`, backslash, double quote, single quote.
- Block comments do not nest.
- Numbers: `123`, `1.5`, `1e5`, `1.5e-3`; no `1.`, `.5`, `_` separators, hex or binary.
- Identifiers: `[A-Za-z_][A-Za-z0-9_]*`, ASCII only.
- Keyword/operator list: see `token_reference.md`.

## Changing the token set
Edit three places in step: the enum in `token_type.hpp`, the matching row in
`kTokenInfo` in `token.cpp` (same order), and the scanner in `lexer.cpp` if the
new token is an operator. `test_tokens.cpp` fails if the enum and table drift.

## Testing
- `tests/lexer/test_tokens.cpp`: enum/table consistency, keyword lookup, `Token`.
- `tests/lexer/test_lexer.cpp`: all lexical categories, locations, errors, EOF,
  determinism. Dependency-free harness in `tests/lexer/test_helpers.hpp`.

## Known limitations
- Columns count bytes, not Unicode characters.
- Source must be fully in memory (`std::string`).
- Literal values are not decoded here.
