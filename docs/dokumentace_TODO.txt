## 5. BST/AVL

### 5.1 Purpose and interface
- [TODO — why the symbol table uses a height-balanced BST]
- [TODO — public operations: `bst_init`, `bst_search`, `bst_insert`, `bst_free`]
- [TODO — return-value convention and failure behavior]
- Using a height balanced tree per assignment
- bst_init - initialized the tree root to NULL
- bst_search - returns true if node is found, false if not
- bst_insert - inserts a node into the tree, then rebalances itself
- bst_free - frees the tree
### 5.2 Node representation and invariants
- [TODO — key ownership (`strdup`/`free`), `SymbolData` payload, height, child pointers]
- Key ownership done through strdup to not make the key string owner of its own string when copying
- SymbolData contains: SymbolType type (equivalent to Types in types.h), bool is_mutable and int id
- bst_node contains: char* key, SymbolData data, int height (height of the node), and left and right child nodes
- [TODO — AVL invariant: balance factor in {-1, 0, 1}]
- Tree balances itself between -1 and 1
- [TODO — height definition for an empty tree vs a leaf]

### 5.3 Operations
- [TODO — search: recursive descent, duplicate handling, missing key]
- [TODO — insert: recursive insertion, duplicate key updates the payload]
- [TODO — free: post-order traversal, key and node deallocation]
- [TODO — error propagation when allocation fails]

### 5.4 Rotations
- [TODO — diagram of LL, RR, LR, RL rotations]
- [TODO — table: case, balance condition, applied rotations]

| Case | Condition | Rotation(s) |
|---|---|---|
| LL | [TODO] | [TODO] |
| RR | [TODO] | [TODO] |
| LR | [TODO] | [TODO] |
| RL | [TODO] | [TODO] |

### 5.5 Complexity
| Operation | Time | Space |
|---|---|---|
| Search | [TODO] | [TODO] |
| Insert | [TODO] | [TODO] |
| Free | [TODO] | [TODO] |

### 5.6 Design notes and limitations
- [TODO — recursion vs iteration, testability, why the node type is currently visible in the header]
- [TODO — planned ADT cleanup/accessors, if relevant]

## 6. Symbol table

### 6.1 ADT boundary
- [TODO — what `symtable.h` exposes and what stays internal]
- [TODO — relationship to `bst.c`/`bst.h`; which module owns the tree]

### 6.2 Scopes
- [TODO — diagram: stack of `scope_t`, each holding a BST root and a pointer to the outer scope]
- [TODO — `symtable_scope_push` / `symtable_scope_pop` behavior and memory ownership]
- [TODO — lookup order: current scope first, then outer scopes]

### 6.3 Symbol model
- [TODO — `SymbolData { SymbolType type; bool is_mutable; }`]
- [TODO — why there is no `is_init`: every inserted symbol is initialized by construction]
- [TODO — why there is no `arr_size` in the base language]

### 6.4 Operations
- [TODO — `symtable_init`, `symtable_free`]
- [TODO — `symtable_insert` (current scope, bool result)]
- [TODO — `symtable_lookup` (all visible scopes)]
- [TODO — `symtable_lookup_local` (current scope only)]
- [TODO — same-scope redefinition vs legal shadowing in an inner scope]

### 6.5 Error handling and ownership
- [TODO — allocation failure → `false` / `Error_internal`]
- [TODO — who owns keys and scope nodes; when they are freed]

## 7. Semantic analysis

### 7.1 Type system
- [TODO — `Type_none`, `Type_int`, `Type_double`, `Type_string`, `Type_unit`, `Type_bool`]
- [TODO — declarable types: Int, Double, String, Unit]
- [TODO — `Type_bool` is an expression-only type; `Type_none` is an inference-failure sentinel]
- [TODO — no arrays, `nil`, or function types in the base model]

### 7.2 Variables: `val`, `var`, mandatory initialization
- [TODO — declaration forms and the fact that an initializer is always required]
- [TODO — `is_mutable = true` for `var`, `false` for `val` and parameters]
- [TODO — effective type is computed before insertion; no placeholder symbol is ever inserted]
- [TODO — why `val x = x` reports undefined (3), not uninitialized (10)]

### 7.3 Type inference and declared types
- [TODO — inference rules from the initializer type]
- [TODO — declared type wins; initializer must be assignable to it]
- [TODO — examples table]

| Declaration | Inferred/effective type | Result |
|---|---|---|
| `val x = 1` | `Int` | ok |
| `val x = 1.5` | `Double` | ok |
| `val x = "a"` | `String` | ok |
| `val x = ()` | `Unit` | ok |
| `val x: Double = 1` | `Double` | ok (`Int → Double`) |
| `val x: Int = 1.5` | — | error 6 |
| `val x = a < b` | — | error 6 (Bool is not declarable) |

### 7.4 Assignment compatibility
- [TODO — exact type match, plus `Int → Double` only]
- [TODO — assignment checks existence (3), mutability (7), compatibility (6)]
- [TODO — assignment does not modify the symbol table; type and mutability are fixed]

### 7.5 Usage
- [TODO — lookup across all visible scopes; missing name → error 3]
- [TODO — no initialization check, because uninitialized symbols cannot exist]

### 7.6 Binary operators
- [TODO — operator priorities and associativity from the specification]
- [TODO — result-type table]

| Operator group | Operand rule | Result |
|---|---|---|
| `+ - * /` | numeric; `+` also `String × String` | `Int` or `Double`; `String` for concatenation |
| `< <= > >=` | numeric pair, or `String × String` | `Bool` |
| `== !=` | same comparable type, or numeric pair | `Bool` |

- [TODO — `Int`/`Double` promotion rule]
- [TODO — rejected combinations and error 6]
- [TODO — comparison chaining is rejected by the parser (non-associative)]
- [TODO — conditions require `Bool`; without BOOLTHEN a comparison result cannot be stored, passed, or returned]

### 7.7 Unary operators
- [TODO — unary `+`/`-` only on numeric operands; result preserves the operand type]
- [TODO — all other operand types → error 6]

### 7.8 Interface with the parser
- [TODO — functions and signatures: `sem_check_var_decl`, `sem_check_var_assign`, `sem_check_var_usage`, `sem_check_binary_op`, `sem_check_unary_op`]
- [TODO — out-parameters are written only on success]
- [TODO — checks are performed bottom-up at every expression reduction]
- [TODO — operator-to-`BinaryOp`/`UnaryOp` mapping is the parser's responsibility]

### 7.9 Error codes used by semantic analysis
| Code | Meaning | Where produced |
|---|---|---|
| 3 | Undefined variable | [TODO] |
| 4 | Redefinition in the same scope | [TODO] |
| 6 | Type/inference/compatibility error | [TODO] |
| 7 | Assignment to an immutable symbol | [TODO] |
| 99 | Internal error (allocation, NULL API argument) | [TODO] |

### 7.10 Consequences for code generation
- [TODO — mixed `Int`/`Double` operands need `INT2FLOAT` before `ADD`/`SUB`/`MUL`]
- [TODO — integer division uses `IDIV`, double division uses `DIV`]
- [TODO — string `+` uses `CONCAT`]
- [TODO — `<`, `>`, `==` use `LT`/`GT`/`EQ`; `<=`, `>=`, `!=` are composed]
- [TODO — AST must retain operand types or the resolved operation variant]
