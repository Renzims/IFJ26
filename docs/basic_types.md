# IFJ26 base types

| Type | Specification |
|---|---|
| `Int` | Signed 32-bit integer |
| `Double` | IEEE 754 binary64 |
| `String` | Immutable ASCII string |
| `Unit` | Single value `()` |
| `Boolean` | Internal comparison-result type; general use requires `BOOLTHEN` |

Implicit conversion: `Int` → `Double` only.
