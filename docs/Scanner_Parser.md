# Token
The `token.h` module defines token types and the `Token_struct` structure. Tokens represent identifiers, keywords, numbers, strings, operators, and separators. End of logical line and end of file are allocated separately.
`Token_struct` stores the token type, lexeme text, length, and position in the source code. The text is stored via a pointer without creating its own copy. Therefore, its contents depend on the lifetime of the Scanner buffer.

# Scanner
`scanner.c` performs lexical analysis using a finite state machine. The choice of state depends on the current character. After recognizing a lexeme, the Scanner determines its type and passes the token to the Parser.
Identifiers are checked for matching keywords. Numbers are parsed taking into account the integer part, fractional part, and exponent. For multi-character operators, the next character is checked.
Regular strings support valid escape sequences. Multi-line strings are enclosed in triple quotes. Single-line comments are skipped until the end of the line. Block comments can be nested. Their nesting is tracked by a counter.

## Scanner Finite State Machine Diagram
```mermaid
flowchart TB
    S(("START"))
    S -->|"letter or _"| W["IDENTIFIER"]
    W -->|"letter, digit, _"| W
    W -->|"end of word"| ID((("ID / KEYWORD")))
    S -->|"digit"| N["INTEGER"]
    N -->|"digit or valid _"| N
    N -->|"."| FD["EXPECT DIGIT"]
    FD -->|"digit"| F["FRACTION"]
    S -->|"."| D["DOT"]
    D -->|"digit"| F
    D -->|"otherwise"| TD((("DOT")))
    F -->|"digit or valid _"| F
    N -->|"e / E"| E["EXPONENT"]
    F -->|"e / E"| E
    E -->|"+ / -"| ES["EXP SIGN"]
    E -->|"digit"| ED["EXP DIGITS"]
    ES -->|"digit"| ED
    ED -->|"digit or valid _"| ED
    N -->|"end of number"| TI((("INT")))
    F -->|"end or d / D"| TF((("DOUBLE")))
    ED -->|"end or d / D"| TF
    S -->|"double quote"| Q["STRING START"]
    Q -->|"two more quotes"| M["MULTILINE"]
    Q -->|"regular string"| ST["STRING"]
    ST -->|"regular character"| ST
    ST -->|"backslash"| ESC["ESCAPE"]
    ESC -->|"valid escape"| ST
    ST -->|"closing quote"| TS((("STRING")))
    M -->|"content including LF"| M
    M -->|"three consecutive quotes"| TS
    S -->|"/"| SL["SLASH"]
    SL -->|"/"| LC["LINE COMMENT"]
    SL -->|"*"| BC["BLOCK COMMENT"]
    SL -->|"otherwise"| OP((("OPERATOR")))
    LC -->|"LF / EOF"| NL((("NEWLINE / SKIP")))
    BC -->|"nested /*"| BC
    BC -->|"*/ while still nested"| BC
    BC -->|"*/ when fully closed"| S
    S -->|"operators and separators"| OP
    S -->|"spaces"| S
    S -->|"LF"| NL
    S -->|"EOF"| EOF((("EOF")))
    S -->|"unknown character"| ERR((("ERROR 1")))
```
## Logical Lines and Indentation
The Scanner distinguishes between physical and logical lines. A newline inside parentheses does not terminate a logical line. Empty lines and lines containing only spaces or comments are skipped.
Indentation is passed as a number `indent`. It shows the number of spaces at the beginning of a logical line. A tab at the beginning of a non-empty line is considered a lexical error. Separate indentation change tokens are not created.
Incorrect numbers, strings, comments, and unknown characters lead to a lexical error with code 1.

# Parser
`parser.c` uses recursive descent to parse the program, functions, and statements. When choosing a construct, the Parser checks the current token. In some cases, additional lookahead `peek` is used.
The program must begin with `import ifj26.*`. Next, function definitions, parameters, and an optional return type are processed. The `@main` annotation is supported. A function body can be written on a single line or as a separate block.
The Parser recognizes `val` and `var` declarations, assignments, function calls, `return`, `if`, `while`, and expressions. Blocks are determined by comparing `indent`. A nested block must have a larger indentation and contain at least one statement. For `if`, `else` is required.

## Grammar of Structural Constructs
Below is a abbreviated notation of the rules used during recursive descent. `NL` denotes the end of a logical line. `EXPR` denotes an expression handled by Precedence. Indentation checks are performed separately.

```text
Program     → import ifj26 . * Definitions EOF
Definitions → Definition Definitions | ε
Definition  → MainOpt def id ( Params ) ResultOpt = Body
MainOpt     → @main | ε
Params      → Param ParamsTail | ε
Param       → id : Type
ParamsTail  → , Param ParamsTail | ε
ResultOpt   → : Type | ε
Type        → Int | Double | String | Unit
Body        → NL Block | Value
Block       → Statement BlockRest
BlockRest   → Statement BlockRest | ε
Statement   → val id TypeOpt = Value
            | var id TypeOpt = Value
            | id = Value
            | id ( Args )
            | return ReturnOpt
            | if EXPR then NL Block else NL Block
            | while EXPR do NL Block
            | EXPR
TypeOpt     → : Type | ε
ReturnOpt   → Value | ε
Value       → EXPR | id ( Args )
Args        → Term ArgsTail | ε
ArgsTail    → , Term ArgsTail | ε
Term        → id | num | dec | str | ( )
```

Statement separators and block placement rules are checked directly in the Parser. For parameter and argument lists, the placement of the trailing comma is also taken into account.

## Parser Rule Selection Table

| Start of Construct | Selected Rule |
|---|---|
| `import` | Start of program |
| `@main`, `def` | Function definition |
| `val`, `var` | Variable declaration |
| `return` | Return from function |
| `if` | Conditional construct |
| `while` | Loop |
| `id` + `=` | Assignment |
| `id` + `(` | Function call |
| Start of expression | Parsing via Precedence |
| End of block | Termination of statement sequence |

# Precedence
`precedence.c` parses expressions using a precedence table and a `Precedence_item` stack. Tokens are divided into nine classes. The relations in the table determine shift, reduce, or error.
On shift, the token is placed on the stack. On reduce, a group of elements is replaced by the result of the expression. For operands, unary and binary operations, corresponding AST nodes are created. Parentheses change the order of parsing.
Unary `+` and `-` are distinguished from binary ones by their position in the expression. Unary operations are processed first, then multiplication and division, addition and subtraction, relations, and equality comparison.

## 9 × 9 Precedence Table

The row indicates the class on top of the stack. The column indicates the class of the input token. `<` means shift. `>` means reduce. `=` is used for matching parentheses. `.` means no valid relation.

```text
         end val (   )   eq  rel add mul un
end       .   <  <   .   <   <   <   <  <
val       >   .  .   >   >   >   >   >  .
(         .   <  <   =   <   <   <   <  <
)         >   .  .   >   >   >   >   >  .
eq        >   <  <   >   .   .   <   <  <
rel       >   <  <   >   .   .   <   <  <
add       >   <  <   >   >   >   >   <  <
mul       >   <  <   >   >   >   >   >  <
un        >   <  <   >   >   >   >   >  <
```

| Class | Meaning |
|---|---|
| `end` | End of expression |
| `val` | Identifier or literal |
| `(`, `)` | Parentheses |
| `eq`, `rel` | Comparisons |
| `add`, `mul` | Arithmetic operations |
| `un` | Unary sign |

The stack has a limit of `P_MAX = 1024`. Invalid token combinations lead to a syntax error. Stack overflow is considered an internal error.

# AST
`ast.h` and `ast.c` define the syntax tree structures and operations on them. All nodes are stored in a dynamic array `Ast_tree`. Connections between them are represented by indices rather than pointers. A zero index means no connection.
Each `Ast_struct` node has a `kind` field. Depending on the kind, it stores a name, value, operator, or type.

| Node Group | Contents |
|---|---|
| Program and functions | Functions, parameters, and blocks |
| Statements | Declarations, assignments, calls, and returns |
| Control | `if` and `while` |
| Expressions | Identifiers, literals, and operations |

When a node is added, the array is expanded. String values are copied into AST memory. Therefore, the tree does not depend on the Scanner buffer. After successful parsing, ownership of the tree is transferred to the calling code. During deallocation, nodes and the strings they own are deleted.