---
geometry: margin=1in
fontsize: 10pt
header-includes:
    - \usepackage{tikz}
    - \usetikzlibrary{shapes.geometric, arrows.meta, positioning}
    - \usepackage{subcaption}
    - \usepackage{float}
    - \usepackage{graphicx}
    - \usepackage{parskip}
    - \usepackage{titlesec}
    - \usepackage{needspace}
    - \usepackage{etoolbox}
    - \usepackage{newunicodechar}
    - \newunicodechar{→}{\ensuremath{\rightarrow}}
    - \newunicodechar{×}{\ensuremath{\times}}
    - \newunicodechar{ε}{\ensuremath{\varepsilon}}
    - \titleformat{\paragraph}[hang]{\normalfont\normalsize\bfseries}{}{0pt}{}
    - \titlespacing*{\paragraph}{0pt}{1.5ex plus 0.5ex}{0.5ex}
    - \AtBeginEnvironment{longtable}{\small}
    - \BeforeBeginEnvironment{longtable}{\needspace{12\baselineskip}}
    - \BeforeBeginEnvironment{verbatim}{\needspace{10\baselineskip}}
colorlinks: true
linkcolor: black
urlcolor: blue
---

\thispagestyle{empty}

\begin{center}
    \vspace*{2cm}
    {\Huge \textbf{IFJ/IAL Project 2026}} \\[0.5cm]
    {\Large vv-BVS variant} \\[0.5cm]
    {\textbf{Date:} 27. 11. 2026} \\
    {\textbf{Git repository:} \url{https://github.com/Renzims/IFJ26}} \\
    {\textbf{Extensions:} FUNEXP, BOOLTHEN, VALMEM} \\
\end{center}

\vspace{0.5cm}
\hrule
\vspace{0.5cm}

\begin{center}
    {\textbf{Authors}}
\end{center}

| Name | Surname | VUT login | VUT ID | Point Split |
| :--: | :-----: | :-------: | :----: | :---------: |
| Ivan | Honchar | `xhonchi00` | 282238 | 33 % |
| Viktor | Vasyliev | `xvasylv00` | 282239 | 33 % |
| Peter | Mihaľ | `xmihal11` | 221894 | 34 % |

\newpage
\setcounter{page}{1}
\tableofcontents

## 1. Team Work and Collaboration
### 1.1 Division of Work

* Ivan Honchar - `xhonchi00`: 
Scanner, token module, parser, precedence analysis, AST and frontend tests.
* Viktor Vasyliev - `xvasylv00`: 
Code generator, built-in functions, integration, Makefile and backend tests.
* Peter Mihaľ - `xmihal11`: 
BST, symtable, semantic analysis and tests regarding these.

### 1.2 Collaboration and Code Review

* The team used a shared Git repository with separate personal branches (`xhonchi00`, `xvasylv00`, `xmihal11`) and merged verified changes into `main`.
* Module interfaces (`token.h`, `ast.h`, `types.h`, `error.h`) were agreed upon before implementation so frontend, semantics, and backend could be developed in parallel.
* Integration issues and extension design (`FUNEXP`, `BOOLTHEN`, `VALMEM`) were coordinated via team chat and regular voice calls, with cross-review before merging to `main`.

### 1.3 Testing Approach

* We wrote white-box unit tests in C inside `tests/` and run all of them using `make test`.
* Memory leaks and undefined behavior were checked manually with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`).
* We also tested full IFJ26 programs by hand and checked our progress against the trial submission reports.

### 1.4 Code Formatting Style

* The project is written in standard C11 and compiled cleanly with `-std=c11 -Wall -Wextra`.
* Each subsystem is separated into `.h`/`.c` pairs inside `src/` with consistent module-prefixed function names (`scanner_struct_*`, `parser_struct_*`, `ast_struct_*`, `bst_*`, `symtable_*`, `sem_check_*`, `code_*`).

### 1.5 AI Use Declaration

* **xmihal11:** Used DeepSeek v4.1 Flash. Used to learn about how binary search trees work, how height balancing works, how I should structure the symbol table and what functions were required in semantic analysis. Also used to run extra tests for written code (these tests are not part of the repo since they weren't written by me). Also used to outline what tests I should perform, along with outlining how the documentation should look like.
* **xvasylv00:** Used Claude Sonnet 5.5 to understand and learn the `IFJcode26` language, as well as to explain specific parts of teammates' code. I also used Gemini Hydrogen to fix some bugs in documentace.pdf.
* **xhonchi00:** Used basic ChatGPT 6 to translate documentation, create the diagram, go through lecture materials, and describe the logic of the implemented modules.

## 2. Architecture and Language Overview

The IFJ26 compiler translates source code from `stdin` into `IFJcode26` target code on `stdout` in four sequential stages connected in `main.c`:

1. **Lexical Analysis (`scanner.c`)** converts the input stream into tokens and tracks logical lines and indentation.
2. **Syntactic Analysis (`parser.c`, `precedence.c`, `ast.c`)** parses program structure using recursive descent and expressions using operator-precedence analysis, building an array-backed AST.
3. **Semantic Analysis (`semantic.c`, `symtable.c`, `bst.c`)** resolves scopes with an AVL-backed symbol table, performs type checking and type inference, and annotates AST nodes with resolved types and unique `symbol_id` values.
4. **Code Generation (`generator.c`, `codegen.c`, `builtins.c`)** walks the annotated AST and emits stack-based `IFJcode26` instructions together with built-in functions.

### 2.1 Base Types

| Type | Specification |
|---|---|
| `Int` | Signed 32-bit integer |
| `Double` | IEEE 754 binary64 |
| `String` | Immutable ASCII string |
| `Unit` | Single value `()` |
| `Boolean` | First-class boolean type (`true`, `false`), enabled by `BOOLTHEN` |

Implicit conversion: `Int` → `Double` only.

### 2.2 Implemented Extensions

* **`FUNEXP`:** Allows function calls inside expressions and expressions as function arguments.
* **`BOOLTHEN`:** Adds `Boolean` type, `true`/`false` literals, `!`, short-circuit `&&`/`||`, `readBoolean()`, optional `else`, and `else if` chains.
* **`VALMEM`:** Adds postfix member access `.toString`, `.toInt`, `.floor`, and `.length` on expressions.

### 2.3 Compiler Exit Codes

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

## 3. Lexical Analysis

### 3.1 Token

The `token.h` module defines token types and the `Token_struct` structure. Tokens represent identifiers, keywords, numbers, strings, operators, and separators. End of logical line and end of file have separate token types.

`Token_struct` stores the token type, lexeme text, length, and position in the source code. The text is stored via a pointer without creating its own copy. Therefore, its contents depend on the lifetime of the Scanner buffer. The Parser preserves the current lexeme in `save` when lookahead is needed, and the AST copies lexeme text into its own memory.

BOOLTHEN extends the token enumeration with `Token_boolean`, `Token_true`, `Token_false`, `Token_not`, `Token_and`, and `Token_or`. FUNEXP uses the existing identifier, parenthesis and comma tokens. VALMEM uses the existing `Token_dot` and `Token_id` tokens; member names are ordinary identifiers.

### 3.2 Scanner

`scanner.c` performs lexical analysis using a finite state machine. The choice of state depends on the current character. After recognizing a lexeme, the Scanner determines its type and passes the token to the Parser.

Identifiers are checked for matching keywords, including `Boolean`, `true`, and `false`. Numbers are parsed taking into account the integer part, fractional part, and exponent. For multi-character operators, the next character is checked. BOOLTHEN adds `!`, `&&`, and `||` while preserving `!=`. A single `&` or `|` causes a lexical error.

Regular strings support valid escape sequences. Multi-line strings are enclosed in triple quotes. Single-line comments are skipped until the end of the line. Block comments can be nested. Their nesting is tracked by a counter.

For VALMEM, `scanner_struct_number()` distinguishes a decimal point followed by a digit from a member-access dot after an integer. In the latter case, it returns `Token_num` and sets `pending_dot` in `Scanner_struct`. The next call to `scanner_struct_get()` returns `Token_dot` and clears the flag without consuming another character. Thus `42.toString` produces `Token_num`, `Token_dot`, and `Token_id`. A leading dot followed by a digit still starts a decimal literal, as in `.5`. A dot not followed by a digit in the ordinary dot-reading path produces `Token_dot`.

#### Scanner Finite State Machine Diagram

The following schematic retains the main recognition paths of the Scanner. Character lookahead, token-return actions, validation checks, comment nesting, logical-line handling, and the `pending_dot` flag are implementation details represented in abbreviated form. Transitions labelled `otherwise` do not consume the lookahead character unless required by the corresponding token.

\begin{figure}[H]
\centering
\includegraphics[width=0.95\textwidth,height=0.80\textheight,keepaspectratio]{docs/mermaid-diagram-scanner.png}
\caption{Scanner FSM}
\end{figure}

#### Logical Lines and Indentation

The Scanner distinguishes between physical and logical lines. A newline inside parentheses does not terminate a logical line. Empty lines and lines containing only spaces or comments are skipped in the ordinary logical-line handling.

Indentation is passed as a number `indent`. It represents the number of spaces at the beginning of a logical line. A tab at the beginning of a non-empty line is considered a lexical error. Separate indentation change tokens are not emitted.

Incorrect numbers, strings, comments, and unknown characters lead to a lexical error with code 1. With VALMEM, an integer followed by a dot without a member name (for example, `42.`) is tokenized as a number and a dot; the incomplete expression is rejected by the Parser with code 2.

## 4. Syntactic Analysis

### 4.1 Parser

`parser.c` uses recursive descent to parse the program, functions, and statements. When choosing a construct, the Parser checks the current token. In some cases, additional lookahead `peek` is used.

The program must begin with `import ifj26.*`. Next, function definitions, parameters, and an optional return type are processed. The `@main` annotation is supported. A function body can be written on a single line or as a separate block. BOOLTHEN adds `Boolean` as a type annotation, mapped to the existing `Type_bool`.

The Parser recognizes `val` and `var` declarations, assignments, function calls, `return`, `if`, `while`, and expressions. Blocks are determined by comparing `indent`. A nested block must have a larger indentation and contain at least one statement.

FUNEXP allows calls inside expressions and expressions as function arguments. `parser_struct_call()` parses each argument through `parser_struct_expr()`. The arguments are linked in source order. The ordinary value-parsing path delegates to Precedence. At the start of a statement, an identifier followed by `=` selects assignment; other expressions, including those starting with a call, are delegated to Precedence.

BOOLTHEN makes `else` optional and allows aligned `else if` chains. `parser_struct_if()` handles a chain recursively and leaves `Ast_if.other` set to `0` when the `else` branch is omitted. The body of each explicit branch remains an indented block. Conditions in `if` and `while` are parsed as expressions. Type checks are performed outside the Parser.

VALMEM is handled within Precedence, so member access is available wherever the Parser delegates to expression analysis. No separate statement rule is needed.

#### Grammar of Structural Constructs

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

#### Parser Rule Selection Table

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

### 4.2 Precedence

`precedence.c` parses expressions using a precedence table and a `Precedence_item` stack. Tokens are divided into twelve terminal classes. The relations in the table determine shift, reduce, or error. The reduced expression class `P_expr` is a nonterminal and is not part of the table.

On shift, the item is placed on the stack. On reduce, a marked group of elements is replaced by the result of the expression. For operands, unary and binary operations, corresponding AST nodes are created. Parentheses change the order of parsing. The `want` flag distinguishes positions expecting an operand from positions expecting an operator or delimiter.

For FUNEXP, an identifier followed by `(` is recognized using `parser_struct_peek()`. `parser_struct_call()` processes the call and recursively parses its arguments. The resulting `Ast_call` is placed on the precedence stack as a single operand. The outer parser continues with the token after the closing parenthesis, without reading it twice.

BOOLTHEN adds logical literals to `P_val`, logical negation to `P_unary`, and two binary classes, `P_and` and `P_or`. VALMEM adds `P_member`. When a dot is shifted, the following identifier is consumed and an `Ast_call` node with `op = Token_dot` is created. During reduction, the preceding expression becomes its receiver. Repeated member accesses are reduced from left to right.

Unary `+` and `-` are distinguished from binary ones by their position in the expression. In the implemented table, member access has the highest precedence, followed by unary operations (`+`, `-`, `!`), multiplication and division, addition and subtraction, relational comparisons, equality comparisons, logical AND, and logical OR. The actual evaluation of operators, including short-circuit evaluation, is outside syntactic analysis.

#### 12 × 12 Precedence Table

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
| `or` | Logical OR (`||`) |
| `mem` | Postfix member access (`.id`) |

The stack has a limit of `P_MAX = 1024` items. Invalid token combinations lead to syntax error 2. Exceeding the stack capacity results in internal error 99.

### 4.3 AST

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
| BOOLTHEN: `!`, `&&`, `||` | Existing `Ast_unary` and `Ast_binary`; the operator is stored in `op` |
| BOOLTHEN: missing `else` | `Ast_if.other` is set to `0` |
| BOOLTHEN: `else if` | `Ast_if.other` points to an `Ast_block` containing another `Ast_if` |
| VALMEM: `.id` | `Ast_call`, `op = Token_dot`, `text` = member name; `left` is the receiver expression |

Standalone expressions, including standalone function calls, are wrapped in `Ast_expr_stmt`. Member access is distinguished from an ordinary call by the `op` field; no new AST structure is required.

## 5. BST/AVL
### 5.1 Purpose and interface
- Symbol table is using a Binary Search Tree to ensure O(log n) worst-case time complexity when
searching, inserting symbols while the keys stay sorted.
- bst_init - initialized the tree root to NULL
- bst_search - traverses the tree for a matching key. Returns true if found
else returns false.
- bst_insert - inserts a new node into the tree (or updates if it exists) and
rebalances ancestors with rotations. On success returns true, else false.
- bst_free - Recursively frees all nodes and resets the root to NULL.

### 5.2 Node representation and invariants
- Each bst_node contains:
- char *key: Dynamically allocated string duplicated with strdup() on insertion. The node owns this
memory, decoupling the symbol table from the caller's string lifetime.
- SymbolData data: Metadata payload containing SymbolType type (mapped from Types in types.h), bool is_mutable and int id.
- int height: Height of the subtree rooted at this node.
- `bst_node *left`, `*right`: Pointers to child subtrees.

**Invariants:**

- BST Ordering: For any node N, all keys in N's left subtree satisfy strcmp(left->key, N->key) < 0
and all the keys in the right subtree satisfy (strcmp(right->key, N->key) > 0.
- Height convection: Empty tree has a height of 0, leaf node has a height of 1
- AVL Balance Invariant: For every node in the tree, the balance factor BF(N) = height(N.left) - height(N.right)
must be {-1, 0, 1}.

### 5.3 Operations
- Search: Performs standard binary search descent comparing strcmp(target, node->key) > 0.
If 0, return true, if > 0, recurse right, if < 0, recurse left. Reaching NULL pointer returns false.
Duplicates cannot exist in the tree.
- Insert: Recursively descends to find the insertion point. If the key already exists, the node's
SymbolData is overwritten in place without making a new node. Otherwise, a new node is allocated, its
height is updated on the way back up the call stack and rotations are triggered if abs(BF) > 1.
- Free: Uses-post order traversal (free left child, free right child, free node->key, free node)
to ensure child pointers are accessed before their parent is deallocated.
Error propagation: If malloc or strdup return NULL during insertion, failure is propagated
up the recursive call stack using boolean return value. 

### 5.4 Rotations

\tikzset{
    avl/.style={circle, draw=black, thick, minimum size=20pt, inner sep=0pt, font=\normalsize\bfseries, fill=white},
    unbal/.style={avl, fill=red!15, draw=red!70!black},
    bal/.style={avl, fill=green!12, draw=green!50!black},
    sub/.style={regular polygon, regular polygon sides=3, draw=black, fill=gray!12, inner sep=1pt, minimum size=22pt, font=\footnotesize},
    bf/.style={font=\scriptsize\ttfamily, text=blue!70!black},
    rotarr/.style={-{Stealth[scale=1.2]}, very thick, draw=blue!75!black},
    rotlbl/.style={font=\small\bfseries, text=blue!75!black, align=center}
}

\begin{figure}[H]
\centering
\begin{subfigure}[t]{0.48\textwidth}
\centering
\begin{tikzpicture}[scale=1.15, transform shape]
    % --- BEFORE ---
    \node[unbal] (z1) at (0,0) {$z$};
    \node[bf, right=2pt of z1] {+2};
    \node[avl] (y1) at (-0.75,-0.95) {$y$};
    \node[bf, left=2pt of y1] {+1};
    \node[sub] (t4_1) at (0.75,-1.0) {$T_4$};
    \node[avl] (x1) at (-1.4,-1.9) {$x$};
    \node[bf, left=2pt of x1] {0};
    \node[sub] (t3_1) at (-0.1,-1.95) {$T_3$};
    \node[sub] (t1_1) at (-1.95,-2.9) {$T_1$};
    \node[sub] (t2_1) at (-0.85,-2.9) {$T_2$};

    \draw[thick] (z1) -- (y1) (z1) -- (t4_1);
    \draw[thick] (y1) -- (x1) (y1) -- (t3_1);
    \draw[thick] (x1) -- (t1_1) (x1) -- (t2_1);

    % --- ARROW ---
    \draw[rotarr] (-0.3,-3.5) -- (-0.3,-4.35) node[midway, right=4pt, rotlbl] {Right($z$)};

    % --- AFTER ---
    \node[bal] (y2) at (-0.3,-4.95) {$y$};
    \node[bf, above=2pt of y2] {0};
    \node[avl] (x2) at (-1.15,-5.9) {$x$};
    \node[bf, left=2pt of x2] {0};
    \node[avl] (z2) at (0.55,-5.9) {$z$};
    \node[bf, right=2pt of z2] {0};
    \node[sub] (t1_2) at (-1.7,-6.9) {$T_1$};
    \node[sub] (t2_2) at (-0.6,-6.9) {$T_2$};
    \node[sub] (t3_2) at (0.0,-6.9) {$T_3$};
    \node[sub] (t4_2) at (1.1,-6.9) {$T_4$};

    \draw[thick] (y2) -- (x2) (y2) -- (z2);
    \draw[thick] (x2) -- (t1_2) (x2) -- (t2_2);
    \draw[thick] (z2) -- (t3_2) (z2) -- (t4_2);
\end{tikzpicture}
\caption{LL Rotation (Single Right)}
\end{subfigure}
\hfill
\begin{subfigure}[t]{0.48\textwidth}
\centering
\begin{tikzpicture}[scale=1.15, transform shape]
    % --- BEFORE ---
    \node[unbal] (z1) at (0,0) {$z$};
    \node[bf, left=2pt of z1] {-2};
    \node[sub] (t1_1) at (-0.75,-1.0) {$T_1$};
    \node[avl] (y1) at (0.75,-0.95) {$y$};
    \node[bf, right=2pt of y1] {-1};
    \node[sub] (t2_1) at (0.1,-1.95) {$T_2$};
    \node[avl] (x1) at (1.4,-1.9) {$x$};
    \node[bf, right=2pt of x1] {0};
    \node[sub] (t3_1) at (0.85,-2.9) {$T_3$};
    \node[sub] (t4_1) at (1.95,-2.9) {$T_4$};

    \draw[thick] (z1) -- (t1_1) (z1) -- (y1);
    \draw[thick] (y1) -- (t2_1) (y1) -- (x1);
    \draw[thick] (x1) -- (t3_1) (x1) -- (t4_1);

    % --- ARROW ---
    \draw[rotarr] (0.3,-3.5) -- (0.3,-4.35) node[midway, right=4pt, rotlbl] {Left($z$)};

    % --- AFTER ---
    \node[bal] (y2) at (0.3,-4.95) {$y$};
    \node[bf, above=2pt of y2] {0};
    \node[avl] (z2) at (-0.55,-5.9) {$z$};
    \node[bf, left=2pt of z2] {0};
    \node[avl] (x2) at (1.15,-5.9) {$x$};
    \node[bf, right=2pt of x2] {0};
    \node[sub] (t1_2) at (-1.1,-6.9) {$T_1$};
    \node[sub] (t2_2) at (0.0,-6.9) {$T_2$};
    \node[sub] (t3_2) at (0.6,-6.9) {$T_3$};
    \node[sub] (t4_2) at (1.7,-6.9) {$T_4$};

    \draw[thick] (y2) -- (z2) (y2) -- (x2);
    \draw[thick] (z2) -- (t1_2) (z2) -- (t2_2);
    \draw[thick] (x2) -- (t3_2) (x2) -- (t4_2);
\end{tikzpicture}
\caption{RR Rotation (Single Left)}
\end{subfigure}
\caption{AVL Single Rotations (§5.4a): Outer-heavy imbalances ($LL$ and $RR$) are resolved in one rotation.}
\end{figure}

\begin{figure}[H]
\centering
\begin{subfigure}[t]{0.48\textwidth}
\centering
\begin{tikzpicture}[scale=1.15, transform shape]
    % --- STEP 0: INITIAL ---
    \node[unbal] (z1) at (0,0) {$z$};
    \node[bf, right=2pt of z1] {+2};
    \node[avl] (y1) at (-0.75,-0.95) {$y$};
    \node[bf, left=2pt of y1] {-1};
    \node[sub] (t4_1) at (0.75,-1.0) {$T_4$};
    \node[sub] (t1_1) at (-1.4,-1.95) {$T_1$};
    \node[avl] (x1) at (-0.1,-1.9) {$x$};
    \node[bf, right=2pt of x1] {0};
    \node[sub] (t2_1) at (-0.65,-2.9) {$T_2$};
    \node[sub] (t3_1) at (0.45,-2.9) {$T_3$};

    \draw[thick] (z1) -- (y1) (z1) -- (t4_1);
    \draw[thick] (y1) -- (t1_1) (y1) -- (x1);
    \draw[thick] (x1) -- (t2_1) (x1) -- (t3_1);

    % --- ARROW 1 ---
    \draw[rotarr] (-0.3,-3.4) -- (-0.3,-4.15) node[midway, right=4pt, rotlbl] {1. Left($y$)};

    % --- STEP 1: INTERMEDIATE ---
    \node[unbal] (z2) at (0,-4.7) {$z$};
    \node[bf, right=2pt of z2] {+2};
    \node[avl] (x2) at (-0.75,-5.65) {$x$};
    \node[bf, left=2pt of x2] {+1};
    \node[sub] (t4_2) at (0.75,-5.7) {$T_4$};
    \node[avl] (y2) at (-1.4,-6.6) {$y$};
    \node[bf, left=2pt of y2] {0};
    \node[sub] (t3_2) at (-0.1,-6.65) {$T_3$};
    \node[sub] (t1_2) at (-1.95,-7.6) {$T_1$};
    \node[sub] (t2_2) at (-0.85,-7.6) {$T_2$};

    \draw[thick] (z2) -- (x2) (z2) -- (t4_2);
    \draw[thick] (x2) -- (y2) (x2) -- (t3_2);
    \draw[thick] (y2) -- (t1_2) (y2) -- (t2_2);

    % --- ARROW 2 ---
    \draw[rotarr] (-0.3,-8.1) -- (-0.3,-8.85) node[midway, right=4pt, rotlbl] {2. Right($z$)};

    % --- STEP 2: FINAL ---
    \node[bal] (x3) at (-0.3,-9.4) {$x$};
    \node[bf, above=2pt of x3] {0};
    \node[avl] (y3) at (-1.15,-10.35) {$y$};
    \node[bf, left=2pt of y3] {0};
    \node[avl] (z3) at (0.55,-10.35) {$z$};
    \node[bf, right=2pt of z3] {0};
    \node[sub] (t1_3) at (-1.7,-11.35) {$T_1$};
    \node[sub] (t2_3) at (-0.6,-11.35) {$T_2$};
    \node[sub] (t3_3) at (0.0,-11.35) {$T_3$};
    \node[sub] (t4_3) at (1.1,-11.35) {$T_4$};

    \draw[thick] (x3) -- (y3) (x3) -- (z3);
    \draw[thick] (y3) -- (t1_3) (y3) -- (t2_3);
    \draw[thick] (z3) -- (t3_3) (z3) -- (t4_3);
\end{tikzpicture}
\caption{LR Double Rotation}
\end{subfigure}
\hfill
\begin{subfigure}[t]{0.48\textwidth}
\centering
\begin{tikzpicture}[scale=1.15, transform shape]
    % --- STEP 0: INITIAL ---
    \node[unbal] (z1) at (0,0) {$z$};
    \node[bf, left=2pt of z1] {-2};
    \node[sub] (t1_1) at (-0.75,-1.0) {$T_1$};
    \node[avl] (y1) at (0.75,-0.95) {$y$};
    \node[bf, right=2pt of y1] {+1};
    \node[avl] (x1) at (0.1,-1.9) {$x$};
    \node[bf, left=2pt of x1] {0};
    \node[sub] (t4_1) at (1.4,-1.95) {$T_4$};
    \node[sub] (t2_1) at (-0.45,-2.9) {$T_2$};
    \node[sub] (t3_1) at (0.65,-2.9) {$T_3$};

    \draw[thick] (z1) -- (t1_1) (z1) -- (y1);
    \draw[thick] (y1) -- (x1) (y1) -- (t4_1);
    \draw[thick] (x1) -- (t2_1) (x1) -- (t3_1);

    % --- ARROW 1 ---
    \draw[rotarr] (0.3,-3.4) -- (0.3,-4.15) node[midway, right=4pt, rotlbl] {1. Right($y$)};

    % --- STEP 1: INTERMEDIATE ---
    \node[unbal] (z2) at (0,-4.7) {$z$};
    \node[bf, left=2pt of z2] {-2};
    \node[sub] (t1_2) at (-0.75,-5.7) {$T_1$};
    \node[avl] (x2) at (0.75,-5.65) {$x$};
    \node[bf, right=2pt of x2] {-1};
    \node[sub] (t2_2) at (0.1,-6.65) {$T_2$};
    \node[avl] (y2) at (1.4,-6.6) {$y$};
    \node[bf, right=2pt of y2] {0};
    \node[sub] (t3_2) at (0.85,-7.6) {$T_3$};
    \node[sub] (t4_2) at (1.95,-7.6) {$T_4$};

    \draw[thick] (z2) -- (t1_2) (z2) -- (x2);
    \draw[thick] (x2) -- (t2_2) (x2) -- (y2);
    \draw[thick] (y2) -- (t3_2) (y2) -- (t4_2);

    % --- ARROW 2 ---
    \draw[rotarr] (0.3,-8.1) -- (0.3,-8.85) node[midway, right=4pt, rotlbl] {2. Left($z$)};

    % --- STEP 2: FINAL ---
    \node[bal] (x3) at (0.3,-9.4) {$x$};
    \node[bf, above=2pt of x3] {0};
    \node[avl] (z3) at (-0.55,-10.35) {$z$};
    \node[bf, left=2pt of z3] {0};
    \node[avl] (y3) at (1.15,-10.35) {$y$};
    \node[bf, right=2pt of y3] {0};
    \node[sub] (t1_3) at (-1.1,-11.35) {$T_1$};
    \node[sub] (t2_3) at (0.0,-11.35) {$T_2$};
    \node[sub] (t3_3) at (0.6,-11.35) {$T_3$};
    \node[sub] (t4_3) at (1.7,-11.35) {$T_4$};

    \draw[thick] (x3) -- (z3) (x3) -- (y3);
    \draw[thick] (z3) -- (t1_3) (z3) -- (t2_3);
    \draw[thick] (y3) -- (t3_3) (y3) -- (t4_3);
\end{tikzpicture}
\caption{RL Double Rotation}
\end{subfigure}
\caption{AVL Double Rotations (§5.4b): Zig-zag imbalances ($LR$ and $RL$) require two sequential rotations to restore balance.}
\end{figure}

| Case | Condition | Rotation(s) |
|---|---|---|
| LL | BF(z) > 1 and BF(z.left) >= 0 | Single right rotation on z |
| RR | BF(z) < -1 and BF(z.right) <= 0 | Single left rotation on z |
| LR | BF(z) > 1 and BF(z.left) < 0 | Left rotation on z.left then right rotation on z |
| RL | BF(z) < -1 and BF(z.right) > 0 | Right rotation on z.right, then left rotation on z |

### 5.5 Complexity
| Operation | Time | Space |
|---|---|---|
| Search | O(log n) | O(log n) |
| Insert | O(log n) | O(log n) |
| Free | O(n) | O(log n) |

### 5.6 Design notes and limitations
- Recursion vs Iteration: Recursive implementations simplify height updates and backtracking rotations
after insertion at the cost of O(logn) stack frames. Because tree height is strictly logarithmic, depth
is bound by AVL height.. 

## 6. Symbol table

### 6.1 ADT boundary
- symtable.h keeps the symtable_t opaque, exposes functions (symtable_init,
symtable_free, symtable_scope_push, symtable_scope_pop, symtable_insert, symtable_lookup,
symtable_lookup_local). Also exposes Sym_insert_result enum.
- Internal implementation: hides the scope_t and symtable_t and all direct calls to bst_node_t* functions.
- Module ownership: symtable acts as a facade and owns the scope stack, each scope_t frame owns
its local BST root (bst_node *) and delegates tree storage, balancing, and node deallocation to bst.c.

### 6.2 Scopes
Lexical scoping is implemented as a linked list acting as LIFO stack of scope_t frames,
where the top pointer represents the innermost active block.

\begin{figure}[htbp]
\centering
\resizebox{\textwidth}{!}{%
\begin{tikzpicture}[
    font=\small\sffamily,
    % Struct box styles
    structhdr/.style={rectangle, draw=black!80, thick, minimum width=3.8cm, minimum height=0.6cm, align=center, font=\small\bfseries\sffamily},
    ptrbox/.style={rectangle, draw=black!80, thick, minimum width=1.9cm, minimum height=0.55cm, align=center, font=\footnotesize\ttfamily, fill=white},
    fullptr/.style={ptrbox, minimum width=3.8cm},
    % Tree node styles
    avlnode/.style={rectangle, rounded corners=3pt, draw=green!45!black, thick, fill=white, align=center, inner sep=4pt, font=\footnotesize\sffamily},
    subtree/.style={regular polygon, regular polygon sides=3, draw=black!75, thick, inner sep=1pt, minimum size=1.15cm, align=center, font=\scriptsize\sffamily},
    % Note / Legend box styles
    opbox/.style={rectangle, rounded corners=4pt, draw=orange!60!black, thick, fill=orange!8, text width=4.8cm, align=left, inner sep=6pt, font=\footnotesize\sffamily},
    % Arrow styles
    ptr/.style={-{Stealth[scale=1.1]}, thick, draw=black!85},
    treeedge/.style={-{Stealth[scale=0.9]}, thick, draw=green!45!black}
]

% ================= 1. LEFT: VERTICAL SCOPE STACK =================

% symtable_t at y = 0
\node[structhdr, fill=blue!15] (sym_h) at (0, 0) {symtable\_t};
\node[fullptr, below=0pt of sym_h] (sym_top) {top *};

% Innermost scope_t at y = -1.9
\node[structhdr, fill=green!15] (s1_h) at (0, -1.9) {scope\_t (Innermost)};
\node[ptrbox, below=0pt of s1_h.south west, anchor=north west] (s1_root) {root *};
\node[ptrbox, below=0pt of s1_h.south east, anchor=north east] (s1_next) {next *};

% Outer scope_t at y = -4.2
\node[structhdr, fill=yellow!20] (s2_h) at (0, -4.2) {scope\_t (Outer Block)};
\node[ptrbox, below=0pt of s2_h.south west, anchor=north west] (s2_root) {root *};
\node[ptrbox, below=0pt of s2_h.south east, anchor=north east] (s2_next) {next *};

% Function scope_t at y = -6.5
\node[structhdr, fill=orange!15] (s3_h) at (0, -6.5) {scope\_t (Function)};
\node[ptrbox, below=0pt of s3_h.south west, anchor=north west] (s3_root) {root *};
\node[ptrbox, below=0pt of s3_h.south east, anchor=north east] (s3_next) {next = NULL};

% Stack vertical links (next* -> top of next frame)
\draw[ptr] (sym_top.south) -- (s1_h.north);
\draw[ptr] (s1_next.south) -- ++(0, -0.25) -| (s2_h.north);
\draw[ptr] (s2_next.south) -- ++(0, -0.25) -| (s3_h.north);

% ================= 2. MIDDLE LANE: LOOKUP DIRECTION =================
\draw[-{Stealth[scale=1.2]}, dashed, very thick, draw=blue!75!black]
    (2.5, -1.9) -- (2.5, -7.0)
    node[midway, right=4pt, align=left, font=\footnotesize\bfseries\sffamily, text=blue!75!black]
    {Lookup:\\Walk outward\\(inner $\rightarrow$ outer)};

% ================= 3. RIGHT: EXPANDED AVL TREE & COLLAPSED BSTs =================

% Background container for Innermost AVL Tree
\draw[rounded corners=6pt, dashed, draw=green!50!black, fill=green!4]
    (5.4, 0.3) rectangle (12.0, -3.7);
\node[font=\footnotesize\bfseries\sffamily, text=green!45!black, anchor=north west]
    at (5.6, 0.15) {Innermost Scope Symbol BST (\texttt{bst\_node *})};

% AVL Nodes (Top-down binary tree)
\node[avlnode] (n_count) at (8.7, -0.65) {\textbf{count} : \texttt{int}\\[-1pt]\scriptsize\color{blue!70!black}bf: 0};
\node[avlnode] (n_avg)   at (6.8, -1.85) {\textbf{avg} : \texttt{double}\\[-1pt]\scriptsize\color{blue!70!black}bf: 0};
\node[avlnode] (n_total) at (10.4, -1.85) {\textbf{total} : \texttt{int}\\[-1pt]\scriptsize\color{blue!70!black}bf: -1};
\node[avlnode] (n_tmp)   at (9.2, -3.10) {\textbf{tmp} : \texttt{int}\\[-1pt]\scriptsize\color{blue!70!black}bf: 0};
\node[avlnode] (n_val)   at (11.4, -3.10) {\textbf{val} : \texttt{int}\\[-1pt]\scriptsize\color{blue!70!black}bf: 0};

% Tree edges with clean L/R label offsets
\draw[treeedge] (n_count) -- (n_avg)   node[midway, above left=0pt, font=\tiny] {L};
\draw[treeedge] (n_count) -- (n_total) node[midway, above right=0pt, font=\tiny] {R};
\draw[treeedge] (n_total) -- (n_tmp)   node[midway, left=2pt, font=\tiny] {L};
\draw[treeedge] (n_total) -- (n_val)   node[midway, right=2pt, font=\tiny] {R};

\draw[ptr, draw=green!45!black]
    (s1_root.west) -- ++(-0.35, 0) -- (-2.25, -1.25) -- (4.9, -1.25) |- (n_count.west);

% Collapsed BSTs aligned with Outer and Function scopes
\node[subtree, fill=yellow!20] (bst2) at (6.1, -4.45) {Outer\\BST};
\node[subtree, fill=orange!15] (bst3) at (6.1, -6.75) {Func\\BST};

\draw[ptr] (s2_root.south) -- ++(0, -0.45) -| (bst2.south);
\draw[ptr] (s3_root.south) -- ++(0, -0.35) -| (bst3.south);

% ================= 4. BOTTOM-RIGHT: OPERATIONS CALLOUTS =================
\node[opbox, anchor=north west] (op1) at (7.2, -4.1) {
    \textbf{1. Insert Locally}\\
    Inserts directly into \texttt{symtable->top->root} (shadows outer variables).
};

\node[opbox, below=0.35cm of op1] (op2) {
    \textbf{2. Pop Scope (Exit Block)}\\
    Post-order traversal frees the entire AVL tree, then frees \texttt{scope\_t}.
};

\end{tikzpicture}%
}
\caption{Symbol Table Scope Stack (§6.2): Each \texttt{scope\_t} owns an independent AVL tree (\texttt{bst\_node *}). Lookups traverse \texttt{next} pointers outward; insertions occur only at \texttt{top}.}
\end{figure}

- symtable_scope_push: Allocates a new scope_t, initializes its BST root with bst_init,
links its parent pointer to the current scope and updates the stack head.
- symtable_scope_pop: Unlinks the top scope_t, calls bst_free on its tree to free all symbols
declared in that block, free the scope_t struct itself and restores parent as the active scope
- Lookup order: Name resolution starts at current scope and walks outward through parent pointers
until a match is found or NULL is reached, ensuring inner declarations shadow outer ones.

### 6.3 Symbol model
- SymbolData structure: Stores semantic metadata: SymbolType type, bool is_mutable, int id.
- No is_init flag: Initializer is syntactically mandatory, so symbol is inserted only after it is checked,
so no is_init is needed.
- No arr_size field: The base language does not support fixed-size arrays, making compile-time
length tracking unnecessary in the symbol payload.

### 6.4 Operations
- symtable_init / symtable_free: symtable_init allocates the symbol table state.
 symtable_free iteratively pops and frees every remaining
scope before freeing the table handle.
- symtable_insert: Checks symtable_lookup_local first. If the key already exists in the
current scope, it rejects the insertion, otherwise it inserts the key and SymbolData into
the current scope's BST.
- symtable_lookup: Searches from the innermost scope outward through all enclosing scopes,
returning the matching symbol's data.
- symtable_lookup_local: Searches only within current scope
- Redefinition vs. Shadowing: Inserting a duplicate in the same scope is caught by
symtable_lookup_local and flagged as semantic redefinition error. Inserting the same
identifier in an inner scope succeeds becasue each scope has an independent BST, legally
shadowing the outer binding until the inner scope is popped.

### 6.5 Error handling and ownership
- symtable owns all scope_t structs.
- each bst_node owns its heap-allocated key
- Symbols and keys remain valid for the exact lifetime of their enclosing lexical block
and are freed when symtable_scope_pop or symtable_free is called.

## 7. Semantic analysis

### 7.1 Type system
- Type_int, Type_double, Type_string, Type_unit, Type_bool (BOOLTHEN): Declarable value types
- Type_none: An internal sentinel value representing an unresolvable or failed type inference, used
to propagate type errors.
- Excluded features: arrays, nullable types

### 7.2 Variables: `val`, `var`, mandatory initialization
- Declaration Forms: Identifiers are introduced with either var name [: Type] = expr
or val name[: Type] = expr. Function parameters follow the binding model as val. Every declaration
syntactically requires an initializer expression.
- Mutability Flag: is_mutable is true for var bindings, false for val bindings and parameters
- Atomic Insertion: The initializer expression is type-checked and the effective type is resolved
before inserting the symbol into the active scope. No unitialised placeholder symbol is ever placed into
the symbol table.
- Self-Referential initializers: Because insertion happens strictly after initializer analysis,
a self-referential declaration like val x = x is correct if right-hand x is in the outer scope, else returns
error 3.

### 7.3 Type inference and declared types
- Type Inference: When an explicit type annotation is omitted (var x = expr), the
variable inherits the resolved type of expr if the type is declarable. Attempting to
infer from a non-declarable type return fails with error 6.
- Explicit Annotations: When a type annotation is provided (val x: T = expr), the declared
type T governs the symbol's type. The initializer expression must be assignment-compatible with T,
else fail with error 6.

| Declaration | Inferred/effective type | Result |
|-------------| ----------------------- | ----- |
| `val x = 1` | `Int` | ok |
| `val x = 1.5` | `Double` | ok |
| `val x = "a"` | `String` | ok |
| `val x = ()` | `Unit` | ok |
| `val x: Double = 1` | `Double` | ok (`Int → Double`) |
| `val x: Int = 1.5` | — | error 6 |
| `val x = a < b` | `Boolean` | ok |

### 7.4 Assignment compatibility
- Compatibility rules: Exact type match Plus Conversion of Int to double with Bool, String and unit being exact.
- Validation order: Reassignment statements validate three conditions in this order:
    1. Existence: x must exist in an enclosing scope (error 3 if missig)
    2. Mutability: x must have is_mutable == true (error 7 if val or a parameter)
    3. Compatibility: The right-hand side expression type must be assignable to x's
    declared/inferred type (error 6 on mismatch)
- Immutability of metadata: Assignment never mutates the symbol table entry; a variable's type
and mutability remain fixed for the lifetime of its scope.

### 7.5 Usage

- Scope resolution: When an identifier appears in an expression, symtable_lookup
searches from the innermost active scope outward to the outermost active scope. If no matching
entry is found, semantic analysis fails with error 3 (undefined variable).
- No initialization check: Because every valid declaration initializes its symbol prior to
symbol table insertion, any identifier resolved via symtable_lookup is guaranteed to hold a valid value.
Runtime or static unitialized-read checks are therefore unnecessary.

### 7.6 Binary operators

- Precedence and Associativity:
    1. Member access (.) - left-associative
    2. Unary (+, -, !), - right-associative
    3. Multiplicative (*, /) - left-associative
    4. Additive (+, -) - left-associative
    5. Relational (<, <=, >, >=) - non-associative
    6. Equality (==, !=) - non-associative
    7. And (&&) - left-associative
    8. Or (||) - left-associative

| Operator group | Operand rule | Result |
|---|---|---|
| `+ - * /` | numeric; `+` also `String × String` | `Int` or `Double`; `String` for concatenation |
| `< <= > >=` | numeric pair, or `String × String` | `Bool` |
| `== !=` | same comparable type, or numeric pair | `Bool` |
| `&& ||` | Bool -> Bool | Bool |

- Numeric Promotion: in any binary operation accepting a numeric pair (Int or Double),
if one operand is Int and the other is Double, the Int operand is implicitly promoted to Double,
and the operation yields Double (or Bool for comparisons). If both operands are Int, arithmetic yields Int.
- Invalid Combinations: Applying arithmetic to String, (except + for String x String), mixing String with numeric types,
or operating on Unit or Bool arithmetic/comparison operands raises error 6.
- Non-Associative Comparisons: Comparison operators are non-associative in the grammar, so chained expressions such as
a < b < c are rejected at parse time (and would otherwise fail because bool cannot be compared with <).

### 7.7 Unary operators
- Numeric Sign Operators: Unary + and - are valid only on Type_int and Type_double operands, preserving the exact
operand type.
- Unary not operator: with the extension of boolthen ! (not) operator negates a boolean statement.
- Type Errors: Applying unary + or - to any other types results in error 6.

### 7.8 Interface with the parser
main.c runs parser_struct_run after it returns, it then runs sem_check_program which then invokes the checks. 

- sem_check_var_decl: Validates initializer compatibility against an optional declared type, checks for same-scope
redefinition and inserts a new symbol.
- sem_check_var_assign: Verifies target existence, mutability and expression assignment compatibility.
- sem_check_var_usage: Resolves an identifier across visible scopes and outputs its SymbolType.
- sem_check_binary_op: Validates operand types for a given BinOp and outputs the resulting SymbolType.
- sem_check_unary_op: Validates the operand type for a given UnaOp and outputs the resulting SymbolType.
Contract and responsibilities:

- Out-parameters (such as SymbolType *out_type) are written only when the semantic check succeeds. On error they remain
untouched or set to Type_none.
- token_to_binop/token_to_unop: Map the lexer Tokens to BinOP/UnaOp

### 7.9 Error codes used by semantic analysis

| Code | Meaning | Where produced |
|---|---|---|
| 3 | Undefined variable/function/type or missing @main | sem_check_var_usage, sem_check_var_assign, check_call, check_main_header |
| 4 | Redefinition of variable/function/parameter | sem_check_var_decl, collect_functions |
| 5 | Wrong argument count/type or invalid main parameters | check_call, check_main_header |
| 6 | Type/inference/compatibility error | sem_check_var_decl, sem_check_var_assign, sem_check_binary_op, sem_check_unary_op |
| 7 | Assignment to an immutable symbol | sem_check_var_assign |
| 10 | Other semantic errors | (currently unused) |
| 99 | Internal error (allocation, NULL API argument) | any sem_check_* function or when symtable_insert fails malloc or strdup |

### 7.10 Consequences for code generation
Because the target code generator emits typed stack-based IFJcode26 instructions, semantic analysis directly dictates instruction selection:

- Implicit Widening: Whenever a binary arithmetic or comparison operation pairs an Int with a Double, the code generator must emit an explicit
INT2FLOATS conversion on the integer operand prior to executing the operation.
- Division Instruction Selection: Integer division (Int / Int) must emit IDIVS (truncating integer division), whereas floating-point division
(Double / Double) or mixed must emit DIVS.
- Overloaded + operator: When + has Type_string opearands, the backend emits CONCAT instead of numeric ADD.
- AST Annotation: To avoid re-running type inference during code generation, AST expression nodes must retain their resolved
SymbolType computed during semantic analysis.

## 8. Code Generation

### 8.1 Overview and Structure

- **Compiler driver:** `main.c` connects all phases of the compiler. First it runs `parser_struct_run` to build AST, then `sem_check_program` checks types and scopes, and finally `generate` prints `IFJcode26` to `stdout`. If any step returns an error, AST is freed and the compiler exits with that error code.
- **`generator.c/h`:** Walks through AST using `generate`, `gen_block` and `gen_expr`, translates statements and expressions, handles control flow, and adds type conversions.
- **`codegen.c/h`:** Contains `code_*` helper functions that print individual `IFJcode26` instructions, escape strings, format numbers, and create unique labels.
- **`builtins.c/h`:** Stores all built-in functions written directly in `IFJcode26` as one `builtins_code` string, which is printed at the end of the program.

Every generated program has the same layout:

\begin{figure}[H]
\centering
\includegraphics[width=0.95\textwidth]{docs/cg-leyout.png}
\caption{Generated \texttt{IFJcode26} Program Layout}
\end{figure}

### 8.2 Stack, Variables, and Function Calls

- **Data stack:** We use data stack for evaluating expressions instead of creating temporary variables for every operation. It makes nested expressions and function calls much simple to generate.
- **Global helpers:** We use three global helper variables `GF@tmp1`, `GF@tmp2` and `GF@res` for throwing away unused values, joining strings, converting mixed types, and checking conditions.
- **Local frame naming:** All function parameters and local variables live in `LF` under the name `LF@<name>_<symbol_id>`. Each variable uses the unique `symbol_id` from semantic analysis, so two variables with the same name in nested blocks dont collide.
- **Declaration hoisting:** In `IFJcode26`, running `DEFVAR` twice for the same variable is a runtime error. To prevent it, `emit_defvars` scan the whole function body and prints all `DEFVAR` instructions at the beginning of the function.
- **Function call steps:**
  1. The caller evaluates arguments from left to right and pushes them onto the stack. If `Double` parameter gets `Int` value, checked with `get_param_type` including `toInt`, `INT2FLOATS` is added.
  2. The caller executes `CREATEFRAME` and `CALL $<name>`.
  3. The function starts with `LABEL $<name>` and `PUSHFRAME`, declares its parameters and local variables, and pops the arguments in reverse order using `pop_params`.
  4. Every function leaves one return value on top of the stack, or `nil@nil` for `Unit`, then calls `POPFRAME` and `RETURN`.

\begin{figure}[H]
\centering
\includegraphics[width=0.98\textwidth]{docs/cg-call.png}
\caption{Stack-Based Calling Convention and Local Frame Lifecycle}
\end{figure}

### 8.3 Expressions and Types

- **Expression evaluation:** In `gen_expr`, every expression puts its result on top of data stack.
- **Literals:** Number literals are parsed by `parse_int_lit` and `parse_double_lit`, which remove underscore separators and `d`/`D` suffixes before printing `PUSHS int@...` or `PUSHS float@%a`. Boolean literals push `bool@true` or `bool@false`, and `Unit` pushes `nil@nil`.
- **String escaping:** `code_push_str` prints strings with characters that have ASCII code `<= 32`, `#`, and `\` escaped into `\xyz` format.
- **Implicit `Int -> Double` conversion:**
  - In binary operations inside `code_binop`, if the left value is `Int` and the right is `Double`, the right value is moved to `GF@tmp1`, the left value is converted with `INT2FLOATS`, and `GF@tmp1` is pushed back. If the left is `Double` and the right is `Int`, `INT2FLOATS` is simply called on the top of the stack.
  - The same conversion is added in variable declarations, assignments using `get_var_type`, function arguments, and return values.

| Operation | Types | Generated Instructions |
|---|---|---|
| `+` | `Int` / `Double` | `ADDS`, with `INT2FLOATS` if mixed |
| `+` | `String + String` | `POPS GF@tmp2`, `POPS GF@tmp1`, `CONCAT GF@res GF@tmp1 GF@tmp2`, `PUSHS GF@res` |
| `-`, `*` | `Int` / `Double` | `SUBS`, `MULS`, with `INT2FLOATS` if mixed |
| `/` | `Int / Int` or `Double` | `IDIVS` for two `Int` values, `DIVS` otherwise |
| `<`, `>` | Numbers or `String` | `LTS`, `GTS` |
| `<=`, `>=` | Numbers or `String` | `GTS` + `NOTS`, `LTS` + `NOTS` |
| `==`, `!=` | Same type or numbers | `EQS`, `EQS` + `NOTS` |
| Unary `+` | `Int` / `Double` | Nothing |
| Unary `-` | `Int` / `Double` | `PUSHS int@-1` or `float@-0x1p+0`, `MULS` |
| Unary `!` | `Boolean` | `NOTS` |

### 8.4 Statements and Control Flow

- **Internal labels:** `code_next_label` creates labels with a simple counter in the format `$&<name>_<id>`. User functions start with `$<name>`, so internal labels can never clash with function names.
- **Blocks:** Statements inside a block are generated by `gen_block(tree, block_id, keep_last)`. The `keep_last` flag tells the generator whether the last statements result should stay on the stack as functions return value.
- **Declarations and assignments:** `Ast_var` and `Ast_assign` evaluate the right side, convert `Int` to `Double` if needed, and save the value with `POPS LF@<name>_<symbol_id>`. If this is the last statement and `keep_last` is true, `nil@nil` is pushed.
- **Expressions and calls:** `Ast_expr_stmt` and `Ast_call` evaluate the expression. If the result is not needed, its removed with `POPS GF@tmp1`. If its the last statement of a function, `Unit` functions discard it and push `nil@nil`, while `Double` functions convert `Int` using `INT2FLOATS`.
- **Return:** `Ast_ret` evaluates the return value or pushes `nil@nil` for empty `return`, applies `Unit` / `Double` rules, and emits `POPFRAME` and `RETURN`.
- **Conditions:** `Ast_if` evaluates the condition and jumps to `$&if_else_<id>` if its not `bool@true`. Both branches receive `keep_last && is_last`. If `s->other == 0`, there is no `else` branch and `nil@nil` is pushed when a value is expected.
- **Loops:** `Ast_while` creates `$&while_start_<id>`, tests the condition, jumps to `$&while_end_<id>` on `false`, generates the body with `keep_last = false`, and jumps back to the start.

### 8.5 Built-in Functions

All built-in functions are placed at the end of the output file after `EXIT int@0`. They use the same stack and frame convention as user functions.

| Function | Parameters | Return | How It Works |
|---|---|---|---|
| `readLine()` | — | `String` | `READ` string; returns `""` on EOF |
| `readInt()` | — | `Int` | `READ` int; returns `0` on EOF |
| `readDouble()` | — | `Double` | `READ` float; returns `0.0` on EOF |
| `readBoolean()` | — | `Boolean` | `READ` bool; returns `false` on EOF |
| `chr(i)` | `Int` | `String` | Converts integer to character using `INT2CHAR` |
| `ord(s, i)` | `String, Int` | `Int` | Checks `0 <= i < len(s)`; returns `-1` if out of range, else `STRI2INT` |
| `toInt(d)` | `Double` | `Int` | Converts `Double` to `Int` using `FLOAT2INT` |
| `strLength(s)` | `String` | `Int` | Returns string length using `STRLEN` |
| `subStr(s, i, j)` | `String, Int, Int` | `String` | Checks valid indices, exits with `40` on error, and copies characters in a loop with `GETCHAR` and `CONCAT` |
| `valmem_floor(x)` | `Double` | `Double` | Converts `x` with `FLOAT2INT` + `INT2FLOAT`; if `x` was smaller than the result, subtracts `1.0` |
| `toStr(x)` | `Any` | `String` | Checks runtime type with `TYPE`: keeps `string`, uses `INT2STR` / `FLOAT2STR`, converts `bool` to `"true"`/`"false"`, and `nil` to `"()"` |
| `print(x)` | `Any` | `Unit` | Checks `TYPE`: prints `"()"` for `nil@nil` or calls `WRITE`, then returns `nil@nil` |

### 8.6 Extensions

- **FUNEXP:** Because every expression and function leaves its result on the stack, nested calls like `2 * f(1 + g(3))` work automatically inside `gen_expr` without extra temporary variables.
- **BOOLTHEN:** Adds `Ast_bool`, unary `!` using `NOTS`, `readBoolean()`, boolean conversion in `$toStr`, and `if` without `else`. Logical `&&` and `||` use short-circuit jumps instead of `ANDS`/`ORS`, so the right side is skipped if the left side already decides the result:

```text
# Short-circuit for lhs && rhs
<lhs>
POPS GF@tmp1
JUMPIFNEQ $&and_false_N GF@tmp1 bool@true
<rhs>
JUMP $&and_end_N
LABEL $&and_false_N
PUSHS bool@false
LABEL $&and_end_N
```

  `||` operator works the same way, jumping to `$&or_true_N` and pushing `bool@true` when the left side is `true`.

- **VALMEM:** Member calls are stored as `Ast_call` with `op == Token_dot` and the value in `left`. `gen_expr` pushes the value onto the stack and calls matching built-in function:

| Expression | Built-in Called |
|---|---|
| `x.toString` | `CALL $toStr` |
| `x.toInt` | `CALL $toInt` |
| `x.floor` | `CALL $valmem_floor` |
| `x.length` | `CALL $strLength` |

## 9. Testing

### 9.1 Strategy
Used module-level Unit tests, integration tests through parser -> semantic -> generator and manual end-to-end runs.
Tests are assertion-based C programs located in the tests/ directory. make test builds and runs every tests/test_*.c program.
Ran ASan/UBSan manually (-fsanitize=address,undefined), since Makefile doesn't enable them by default. There is no external test framework or CI.

### 9.2 Test inventory
| Test file | Type | Main coverage |
| :-------: | :--: | :-----------: |
| `tests/test_bst.c` | unit, white-box | init/free, insert/search, duplicates, rotations, invariants, randomized trees, key ownership, NULL arguments |
| `tests/test_symtable.c` | unit | scope push/pop, insert, duplicate, shadowing, lookup/local lookup, depth, function table, no-scope insert |
| `tests/test_semantic.c` | unit, table-driven | declarations, inference, declared types, mutability, undefined names, binary/unary operator matrix, NULL out-parameters |
| `tests/test_scanner.c` | white-box scanner+ parser | tokens, indentation, strings, comments, lexical errors, precedence, associativity, unary operators, AST shapes, syntax errors |
| `tests/test_codegen.c` | unit | instruction emission, literals, variables, conversions, operators, labels, calls, builtins |
| `tests/test_generator.c` | integration | parser -> semantic -> generator on a full program; prologue, locals, Int->Double, function calls |

### 9.3 Data structures and semantic analysis

**BST/AVL**

- bst_init produces an empty tree and bst_free resets the root to NULL.
- Insert/search on empty and non-empty trees.
- Duplicate keys updates SymbolData in place without creating a second node. Test duplicates at the root, in the middle and at a leaf.
- LL, RR, LR, RL rotations produce the expected root, children heights and searchability.
- The invariant checker verifies BST ordering, stored heights and balance factors.
- Sorted ascending and descending insertions, then randomized trees of roughly 500-5000 keys.
- Key ownership: changing the caller's buffer after insertion does not change the stored key.
- NULL arguments and repeated bst_free/bst_init calls.

**Symbol table**

- Push/pop and symtable_depth
- Insert, duplicate in the same scope, shadowing in an inner scope, lookup outward, and symtable_lookup_local.
- Function-table insert/lookup/duplicate and function info fields.
- Insert with no active scope returns Sym_insert_no_scope.
- Monotonic symbol IDs across scopes.

**Semantic analysis**

- Declarations with val/var, explicit types and inference.
- Int->Double compatibility and rejection of invalid narrowing.
- Redefinition, shadowing, immutable assignment, undefined names.
- The table-driven binary operator cases: arithmetic, string concatenation, comparisons, equality, boolean equality, unit equality and Type_none.
- Unary +, - and !, including invalid operand types.
- NULL output parameters produce internal errors.

### 9.4 Frontend and code generation

**Scanner and parser**

- `tests/test_scanner.c` uses C assertions and a custom `getchar()` replacement to feed source inputs directly into the scanner and parser.
- Verifies token recognition, logical lines and indentation, multiline strings, nested block comments, and lexical errors (code 1).
- Checks expression precedence, unary and binary operators, AST node structure, and syntax errors (code 2).

**Code generation**

- `tests/test_codegen.c` tests individual `code_*` helpers: literals, string escaping, unique labels, frame instructions, mixed `Int`/`Double` operations, and calls.
- `tests/test_generator.c` runs the full `parser -> semantic -> generator` pipeline on sample programs covering functions, variable shadowing, `if`/`while` blocks, implicit `Int -> Double` conversions, and built-in calls, then checks the emitted `IFJcode26` output.

### 9.5 Limitations

- No fuzzing or exhaustive conformance tests.
- The scanner and parser tests are white-box and depend on internal structures.
- The generator test checks emitted text, not execution under the interpreter.
- Some error paths and extension combinations are covered manually rather than automatically.

