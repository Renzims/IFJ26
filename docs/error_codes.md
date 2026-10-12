# Compiler exit codes

| Code | Meaning |
|---|---|
| `0` | Success |
| `1` | Lexical error |
| `2` | Syntax error |
| `3` | Undefined function, variable, or type; missing `@main` |
| `4` | Forbidden redefinition |
| `5` | Invalid function arguments or `@main` parameters |
| `6` | Type compatibility or inference error |
| `7` | Assignment to an immutable variable or parameter |
| `10` | Other semantic error |
| `99` | Internal compiler error |
