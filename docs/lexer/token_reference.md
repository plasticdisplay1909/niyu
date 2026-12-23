# Token Reference

PROVISIONAL: reconcile with the approved language specification.
Enumerator names are what the parser uses (`TokenType::KwLet`, ...).

## Keywords
| Token | Lexeme |
|---|---|
| KwLet | `let` |
| KwFn | `fn` |
| KwReturn | `return` |
| KwIf | `if` |
| KwElse | `else` |
| KwWhile | `while` |
| KwFor | `for` |
| KwBreak | `break` |
| KwContinue | `continue` |
| KwTrue | `true` |
| KwFalse | `false` |
| KwInt | `int` |
| KwFloat | `float` |
| KwBool | `bool` |
| KwString | `string` |
| KwChar | `char` |
| KwVoid | `void` |

## Operators
| Group | Token : lexeme |
|---|---|
| Arithmetic | Plus `+`, Minus `-`, Star `*`, Slash `/`, Percent `%` |
| Relational | EqualEqual `==`, BangEqual `!=`, Less `<`, LessEqual `<=`, Greater `>`, GreaterEqual `>=` |
| Logical | AmpAmp `&&`, PipePipe `\|\|`, Bang `!` |
| Assignment | Assign `=`, PlusAssign `+=`, MinusAssign `-=`, StarAssign `*=`, SlashAssign `/=`, PercentAssign `%=` |
| Other | Arrow `->` |

## Punctuation
LParen `(`, RParen `)`, LBrace `{`, RBrace `}`, LBracket `[`, RBracket `]`,
Comma `,`, Semicolon `;`, Colon `:`, Dot `.`

## Literals and names
| Token | Form | Examples |
|---|---|---|
| Identifier | letter or `_`, then letters, digits, `_` | `x`, `_tmp`, `count2` |
| IntLiteral | digits | `0`, `42` |
| FloatLiteral | digits `.` digits and/or exponent | `3.14`, `1e5`, `1.5e-3` |
| StringLiteral | double-quoted, single line | `"hello"` |
| CharLiteral | single-quoted, one char or escape | `'a'` |

Lexemes are raw source text: string and char lexemes include their quotes and
undecoded escapes. A leading `-` is a separate Minus token, not part of the number.

## Special tokens
| Token | Meaning |
|---|---|
| EndOfFile | End of input. Always last, empty lexeme. |
| Error | Lexical error. Lexeme is the offending text; details in `Lexer::diagnostics()`. |
| Count | Internal sentinel. Never produced. |

## Not tokens
Whitespace and comments (`// ...` and `/* ... */`) are skipped.

## Diagnostic messages
- unexpected character 'c' / unexpected character (code N)
- unexpected '&' (did you mean '&&'?) / unexpected '|' (did you mean '||'?)
- unterminated string literal / unterminated character literal
- invalid escape sequence in string literal / in character literal
- empty character literal
- character literal contains more than one character
- malformed exponent in number literal
- invalid suffix on number literal
- unterminated block comment
