---
geometry: margin=1in
header-includes:
    - \usepackage{tikz}
    - \usetikzlibrary{shapes.geometric, arrows.meta, positioning}
    - \usepackage{subcaption}
    - \usepackage{float}
colorlinks: true
urlcolor: blue
--- 
\thispagestyle{empty}

\begin{center}
    \vspace*{2cm}
    {\Huge \textbf{IFJ/IAL project 2026}} \\[0.5cm]
    {\Large vv-BVS variant} \\[0.5cm]
    {\textbf{Date:} 26.11.2026} \\
    {\textbf{Git repository:}} \\
    {\textbf{Extensions:} FUNEXP, BOOLTHEN, VALMEM} \\
\end{center}

\vspace{0.5cm}
\hrule
\vspace{0.5cm}

\begin{center}
    {\textbf{Authors}} \\
\end{center}

| Name | Surname | VUT login | VUT id | Point Split |
| :--: | :-----: | :-------: | :----: | :---------: |
| ---- | ------- | xhonchi00 | ------ | 34 |
| ---- | ------- | xvasylv00 | ------ | 33 |
| Peter | Mihaľ | xmihal11 | 221894 | 33 | 

\newpage
\setcounter{page}{1}

## 1. Team work and collaboration

### 1.1 Division of work
Peter Mihal - xmihal11:
BST, symtable, semantic analysis and tests regarding these.

### 1.2 Collaboration and code review
- [TODO — max. a few bullets: branching model, PR review, approval rules, issue tracking]

### 1.3 Testing approach
- [TODO — max. a few bullets: unit tests, table-driven tests, sanitizers, manual end-to-end tests]
White box unit tests, running Asan and UBsan.

### 1.4 Code formatting style
- [TODO — e.g. clang-format, brace style, naming conventions]

### 1.5 AI use declaration
- xmihal11: Used DeepSeek v4.1 Flash. Used to learn about how binary search trees work, how height balancing works,
how I should structure the symbol table and what functions were required in semantic analysis. Also used to run extra
tests for written code (these tests are not part of the repo since they weren't written by me). Also used to outline
what tests I should perform, along with outlining how the documentation should look like.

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
| `val x = a < b` | — | ok |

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
    1. Member access - 
    2. Unary (+, -, !), - right-associative
    3. Multiplicative (*, /) - left-associative
    4. Additive (+, -) - left-associative
    5. Relational (<, <=, >, >=) - non-associative
    6. Equality (==, !=) - non-associative
    7. and
    8. or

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

### 9.5 Limitations

- No fuzzing or exhaustive conformance tests.
- The scanner and parser tests are white-box and depend on internal structures.
- The generator test checks emitted text, not execution under the interpreter.
- Some error paths and extension combinations are covered manually rather than automatically.

