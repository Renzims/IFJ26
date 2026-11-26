# Token
The `token.h` module defines token types and the `Token_struct` structure. Tokens represent identifiers, keywords, numbers, strings, operators, and separators. End of logical line and end of file have separate token types.
`Token_struct` stores the token type, lexeme text, length, and position in the source code. The text is stored via a pointer without creating its own copy. Therefore, its contents depend on the lifetime of the Scanner buffer. The Parser preserves the current lexeme in `save` when lookahead is needed, and the AST copies lexeme text into its own memory.
BOOLTHEN extends the token enumeration with `Token_boolean`, `Token_true`, `Token_false`, `Token_not`, `Token_and`, and `Token_or`. FUNEXP uses the existing identifier, parenthesis and comma tokens. VALMEM uses the existing `Token_dot` and `Token_id` tokens; member names are ordinary identifiers.

# Scanner
`scanner.c` performs lexical analysis using a finite state machine. The choice of state depends on the current character. After recognizing a lexeme, the Scanner determines its type and passes the token to the Parser.
Identifiers are checked for matching keywords, including `Boolean`, `true`, and `false`. Numbers are parsed taking into account the integer part, fractional part, and exponent. For multi-character operators, the next character is checked. BOOLTHEN adds `!`, `&&`, and `||` while preserving `!=`. A single `&` or `|` causes a lexical error.
Regular strings support valid escape sequences. Multi-line strings are enclosed in triple quotes. Single-line comments are skipped until the end of the line. Block comments can be nested. Their nesting is tracked by a counter.
For VALMEM, `scanner_struct_number()` distinguishes a decimal point followed by a digit from a member-access dot after an integer. In the latter case, it returns `Token_num` and sets `pending_dot` in `Scanner_struct`. The next call to `scanner_struct_get()` returns `Token_dot` and clears the flag without consuming another character. Thus `42.toString` produces `Token_num`, `Token_dot`, and `Token_id`. A leading dot followed by a digit still starts a decimal literal, as in `.5`. A dot not followed by a digit in the ordinary dot-reading path produces `Token_dot`.

## Scanner Finite State Machine Diagram
The following schematic retains the main recognition paths of the Scanner. Character lookahead, token-return actions, validation checks, comment nesting, logical-line handling, and the `pending_dot` flag are implementation details represented in abbreviated form. Transitions labelled `otherwise` do not consume the lookahead character unless required by the corresponding token.

```mermaid
flowchart TB
    S(("START"))
    GET["NEXT TOKEN"] -->|"pending_dot = 0"| S
    GET -->|"pending_dot = 1; clear flag"| TD
    S -->|"letter or _"| W["IDENTIFIER"]
    W -->|"letter, digit, _"| W
    W -->|"end of word"| ID((("ID / KEYWORD / BOOLEAN")))
    S -->|"digit"| N["INTEGER"]
    N -->|"digit or valid _"| N
    N -->|"."| FD["EXPECT DIGIT"]
    FD -->|"digit"| F["FRACTION"]
    FD -->|"not a digit; set pending_dot"| TI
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
    Q -->|"empty string"| TS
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
    BC -->|"*/ closed; no LF"| S
    BC -->|"*/ closed; contains LF"| NL
    S -->|"!"| NOT["NOT START"]
    NOT -->|"="| NE((("NOT EQUAL")))
    NOT -->|"otherwise"| TN((("NOT")))
    S -->|"ampersand"| AND["AND START"]
    AND -->|"ampersand"| TA((("AND")))
    AND -->|"otherwise"| ERR
    S -->|"vertical bar"| OR["OR START"]
    OR -->|"vertical bar"| TO((("OR")))
    OR -->|"otherwise"| ERR
    S -->|"other operators and separators"| OP
    S -->|"spaces"| S
    S -->|"LF"| NL
    S -->|"EOF"| EOF((("EOF")))
    S -->|"unknown character"| ERR((("ERROR 1")))
```

## Logical Lines and Indentation
The Scanner distinguishes between physical and logical lines. A newline inside parentheses does not terminate a logical line. Empty lines and lines containing only spaces or comments are skipped in the ordinary logical-line handling.
Indentation is passed as a number `indent`. It represents the number of spaces at the beginning of a logical line. A tab at the beginning of a non-empty line is considered a lexical error. Separate indentation change tokens are not emitted.
Incorrect numbers, strings, comments, and unknown characters lead to a lexical error with code 1. With VALMEM, an integer followed by a dot without a member name (for example, `42.`) is tokenized as a number and a dot; the incomplete expression is rejected by the Parser with code 2.

# Parser
`parser.c` uses recursive descent to parse the program, functions, and statements. When choosing a construct, the Parser checks the current token. In some cases, additional lookahead `peek` is used.
The program must begin with `import ifj26.*`. Next, function definitions, parameters, and an optional return type are processed. The `@main` annotation is supported. A function body can be written on a single line or as a separate block. BOOLTHEN adds `Boolean` as a type annotation, mapped to the existing `Type_bool`.
The Parser recognizes `val` and `var` declarations, assignments, function calls, `return`, `if`, `while`, and expressions. Blocks are determined by comparing `indent`. A nested block must have a larger indentation and contain at least one statement.
FUNEXP allows calls inside expressions and expressions as function arguments. `parser_struct_call()` parses each argument through `parser_struct_expr()`. The arguments are linked in source order. The ordinary value-parsing path delegates to Precedence. At the start of a statement, an identifier followed by `=` selects assignment; other expressions, including those starting with a call, are delegated to Precedence.
BOOLTHEN makes `else` optional and allows aligned `else if` chains. `parser_struct_if()` handles a chain recursively and represents a missing `else` as a block containing the Unit literal `()`. The body of each explicit branch remains an indented block. Conditions in `if` and `while` are parsed as expressions. Type checks are performed outside the Parser.
VALMEM is handled within Precedence, so member access is available wherever the Parser delegates to expression analysis. No separate statement rule is needed.

## Grammar of Structural Constructs
Below is an abbreviated notation of the structural constructs handled by recursive descent. `NL` denotes the end of a logical line. `EXPR` denotes an expression handled by Precedence. Indentation, statement separators, and trailing-comma restrictions are checked separately. The notation summarizes the implemented paths; it is not a complete formal LL grammar or LL table.

```text
Program     → import ifj26 . * NL Definitions EOF
Definitions → Definition Definitions | ε
Definition  → MainOpt def id ( Params ) ResultOpt = Body
MainOpt     → @main MainSep | ε
MainSep     → NL | ε
Params      → Param ParamsTail | ε
Param       → id : Type
ParamsTail  → , Param ParamsTail | ε
ResultOpt   → : Type | ε
Type        → Int | Double | String | Unit | Boolean
Body        → NL Block | EXPR
Block       → Statement BlockRest
BlockRest   → Statement BlockRest | ε
Statement   → val id TypeOpt = EXPR
            | var id TypeOpt = EXPR
            | id = EXPR
            | return ReturnOpt
            | If
            | while EXPR do NL Block
            | EXPR
If          → if EXPR then NL Block ElseOpt
ElseOpt     → else ElseBody | ε
ElseBody    → NL Block | If
TypeOpt     → : Type | ε
ReturnOpt   → EXPR | ε
```

Function calls are recognized as operands in expressions, using the existing call-parsing function:

```text
Call        → id ( Args )
Args        → EXPR ArgsTail | ε
ArgsTail    → , EXPR ArgsTail | ε
```

Statement separators and block placement rules are checked directly in the Parser. For parameter and argument lists, a trailing comma is accepted only when the closing parenthesis is on a later physical line. The prologue may also end directly at EOF; the presence of a valid entry function is not checked by this structural rule.

## Parser Rule Selection Table

| Start of Construct | Selected Rule |
|---|---|
| `import` | Start of program |
| `@main`, `def` | Function definition |
| `val`, `var` | Variable declaration |
| `return` | Return from function |
| `if` | Conditional construct |
| Aligned `else` after an `if` block | Else block or recursive `else if` |
| `while` | Loop |
| `id` + `=` | Assignment |
| `id` + `(` in an expression | Function call handled as an operand |
| Other expression starts, including `true`, `false`, and `!` | Parsing via Precedence |
| End of block | Termination of statement sequence |

# Precedence
`precedence.c` parses expressions using a precedence table and a `Precedence_item` stack. Tokens are divided into twelve terminal classes. The relations in the table determine shift, reduce, or error. The reduced expression class `P_expr` is a nonterminal and is not part of the table.
On shift, the item is placed on the stack. On reduce, a marked group of elements is replaced by the result of the expression. For operands, unary and binary operations, corresponding AST nodes are created. Parentheses change the order of parsing. The `want` flag distinguishes positions expecting an operand from positions expecting an operator or delimiter.
For FUNEXP, an identifier followed by `(` is recognized using `parser_struct_peek()`. `parser_struct_call()` processes the call and recursively parses its arguments. The resulting `Ast_call` is placed on the precedence stack as a single operand. The outer parser continues with the token after the closing parenthesis, without reading it twice.
BOOLTHEN adds logical literals to `P_val`, logical negation to `P_unary`, and two binary classes, `P_and` and `P_or`. VALMEM adds `P_member`. When a dot is shifted, the following identifier is consumed and an `Ast_call` node with `op = Token_dot` is created. During reduction, the preceding expression becomes its receiver. Repeated member accesses are reduced from left to right.
Unary `+` and `-` are distinguished from binary ones by their position in the expression. In the implemented table, member access has the highest precedence, followed by unary operations (`+`, `-`, `!`), multiplication and division, addition and subtraction, relational comparisons, equality comparisons, logical AND, and logical OR. The actual evaluation of operators, including short-circuit evaluation, is outside syntactic analysis.

## 12 × 12 Precedence Table
The row indicates the topmost terminal class on the stack. The column indicates the class of the input token. `<` means shift with a reduction marker. `>` means reduce. `=` is used for matching parentheses. `.` represents a zero entry (no valid relation), except that `end`/`end` accepts a single completed expression on the stack. The table below is transcribed from the current `precedence_table` in `precedence.c`.

```text
       end val   (   )  eq rel add mul  un and  or mem
end      .   <   <   .   <   <   <   <   <   <   <   <
val      >   .   .   >   >   >   >   >   .   >   >   >
(        .   <   <   =   <   <   <   <   <   <   <   <
)        >   .   .   >   >   >   >   >   .   >   >   >
eq       >   <   <   >   .   .   <   <   <   >   >   <
rel      >   <   <   >   .   .   <   <   <   >   >   <
add      >   <   <   >   >   >   >   <   <   >   >   <
mul      >   <   <   >   >   >   >   >   <   >   >   <
un       >   <   <   >   >   >   >   >   <   >   >   <
and      >   <   <   >   <   <   <   <   <   >   >   <
or       >   <   <   >   <   <   <   <   <   <   >   <
mem      >   .   .   >   >   >   >   >   .   >   >   >
```

| Class | Meaning |
|---|---|
| `end` | End of expression (logical newline, semicolon, EOF, `then`, `do`, `else`, comma, or closing parenthesis of the enclosing construct) |
| `val` | Identifier, literal (including Boolean and Unit), or completed function call |
| `(`, `)` | Parentheses |
| `eq` | Equality and inequality (`==`, `!=`) |
| `rel` | Relational comparisons (`<`, `<=`, `>`, `>=`) |
| `add`, `mul` | Arithmetic operations (`+`, `-`, `*`, `/`) |
| `un` | Unary operators (`+`, `-`, `!`) |
| `and` | Logical AND (`&&`) |
| `or` | Logical OR (`\|\|`) |
| `mem` | Postfix member access (`.id`) |

Each invocation of the expression parser allocates its own stack in dynamic memory and releases it before returning. The stack has a limit of `P_MAX = 1024` items per invocation. This avoids placing the entire stack array on the C call stack for nested function calls. Invalid token combinations lead to syntax error 2. Exceeding the stack capacity or failing to allocate memory results in internal error 99.

# AST
`ast.h` and `ast.c` define the syntax tree structures and operations on them. All nodes are stored in a dynamic array `Ast_tree`. Connections between them are represented by indices rather than pointers. A zero index means no connection.
Each `Ast_struct` node has a `kind` field. Depending on the kind, it stores a name, value, operator, or type. The extensions retain the existing fields `left`, `right`, `body`, `other`, and `next`.

| Node Group | Contents |
|---|---|
| Program and functions | Functions, parameters, and blocks |
| Statements | Declarations, assignments, calls, and returns |
| Control | `if`, optional `else`, `else if`, and `while` |
| Expressions | Identifiers, numeric, string, Unit and Boolean literals, operations, function calls and member access |

The following conventions describe the representation of the extensions:

| Construct | AST representation |
|---|---|
| FUNEXP: function call | `Ast_call`, `op = Token_id`, `text` = function name; `left` is the first argument expression, subsequent arguments are linked through `next` |
| BOOLTHEN: `true`, `false` | `Ast_bool`, `op = Token_true` or `Token_false` |
| BOOLTHEN: `!`, `&&`, `\|\|` | Existing `Ast_unary` and `Ast_binary`; the operator is stored in `op` |
| BOOLTHEN: missing `else` | `Ast_if.other` points to an `Ast_block` containing an `Ast_expr_stmt` with an `Ast_unit` expression |
| BOOLTHEN: `else if` | `Ast_if.other` points to an `Ast_block` containing another `Ast_if` |
| VALMEM: `.id` | `Ast_call`, `op = Token_dot`, `text` = member name; `left` is the receiver expression |

A standalone expression with an `Ast_call` root is stored directly as a statement by `parser_struct_expr_stmt()`. Other standalone expressions are wrapped in `Ast_expr_stmt`. Member access is distinguished from an ordinary call by the `op` field; no new AST structure is required.


# Testing and Integration
`tests/test_scanner.c` uses standard C assertions and a replacement for `getchar()` to supply test input. It tests token sequences, AST structure, valid programs and expected lexical or syntax errors, including nested calls, Boolean precedence, optional branches and chained member access.
The available frontend source snapshot passes all six test groups: Scanner, Precedence, Parser + AST, FUNEXP, BOOLTHEN, and VALMEM. This verifies the tested frontend paths, not the complete compiler.
Semantic analysis and code generation must interpret the extended AST conventions. In particular, the frontend does not check function signatures or receiver types, implement `readBoolean()` at runtime, perform short-circuit evaluation, or calculate `.floor`. The four VALMEM members specified by the language are `toString`, `toInt`, `floor`, and `length`; the parser accepts an identifier after the dot and leaves member validity and receiver type checks to semantic analysis. Full extension support must be verified by integrated compiler tests.

