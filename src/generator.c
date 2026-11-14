/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#define _POSIX_C_SOURCE 200809L
#include "generator.h"
#include "codegen.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"
#include <stdlib.h>
#include <string.h>

static symtable_t *st = NULL;
static Types cur_fout = Type_unit;

static int check_func(Ast_tree *tree, int f_id);

static FuncInfo *add_func(const char *name, Types ret, int pcount, int node_id) {
    FuncInfo *fn = calloc(1, sizeof(FuncInfo));
    if (fn == NULL) {
        return NULL;
    }
    fn->name = strdup(name);
    fn->param_count = pcount;
    fn->declared_return = ret;
    fn->inferred_return = Type_none;
    fn->has_declared_return = (ret != Type_none);
    fn->ast_node = node_id;
    if (pcount > 0) {
        fn->param_names = calloc((size_t)pcount, sizeof(char *));
        fn->param_types = calloc((size_t)pcount, sizeof(SymbolType));
    }
    if (symtable_func_insert(st, fn) != Sym_insert_ok) {
        symtable_func_free(fn);
        return NULL;
    }
    return fn;
}

static void add_builtin(const char *name, Types ret, int n, Types t0, Types t1, Types t2) {
    FuncInfo *fn = add_func(name, ret, n, 0);
    if (fn == NULL) {
        return;
    }
    fn->checked = true;
    if (n > 0) fn->param_types[0] = t0;
    if (n > 1) fn->param_types[1] = t1;
    if (n > 2) fn->param_types[2] = t2;
}

static void init_builtins(void) {
    add_builtin("readLine", Type_string, 0, Type_none, Type_none, Type_none);
    add_builtin("readInt", Type_int, 0, Type_none, Type_none, Type_none);
    add_builtin("readDouble", Type_double, 0, Type_none, Type_none, Type_none);
    add_builtin("readBoolean", Type_bool, 0, Type_none, Type_none, Type_none);
    add_builtin("chr", Type_string, 1, Type_int, Type_none, Type_none);
    add_builtin("toInt", Type_int, 1, Type_double, Type_none, Type_none);
    add_builtin("strLength", Type_int, 1, Type_string, Type_none, Type_none);
    add_builtin("toStr", Type_string, 1, Type_none, Type_none, Type_none);
    add_builtin("print", Type_unit, 1, Type_none, Type_none, Type_none);
    add_builtin("ord", Type_int, 2, Type_string, Type_int, Type_none);
    add_builtin("subStr", Type_string, 3, Type_string, Type_int, Type_int);
}

static void clean_num(char *s) {
    if (s == NULL) {
        return;
    }
    int j = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] != '_' && s[i] != 'd' && s[i] != 'D') {
            s[j++] = s[i];
        }
    }
    s[j] = '\0';
}

static BinaryOp get_binop(Token op) {
    switch (op) {
        case Token_plus: return BinOp_add;
        case Token_minus: return BinOp_sub;
        case Token_star: return BinOp_mul;
        case Token_slash: return BinOp_div;
        case Token_less: return BinOp_lt;
        case Token_less_equal: return BinOp_le;
        case Token_greater: return BinOp_gt;
        case Token_greater_equal: return BinOp_ge;
        case Token_equal: return BinOp_eq;
        default: return BinOp_neq;
    }
}

static int check_ret_type(FuncInfo *fn, Types t) {
    if (fn == NULL) {
        return Error_ok;
    }
    if (fn->has_declared_return) {
        if (fn->declared_return == t || (fn->declared_return == Type_double && t == Type_int)) {
            return Error_ok;
        }
        return Error_type;
    }
    if (fn->inferred_return != Type_double) {
        fn->inferred_return = t;
    }
    return Error_ok;
}

static int check_expr(Ast_tree *tree, int id) {
    if (id <= 0 || id > tree->count) {
        return Error_internal;
    }
    Ast_struct *n = &tree->data[id];
    switch (n->kind) {
        case Ast_num: n->type = Type_int; return Error_ok;
        case Ast_dec: n->type = Type_double; return Error_ok;
        case Ast_str: n->type = Type_string; return Error_ok;
        case Ast_unit: n->type = Type_unit; return Error_ok;
        case Ast_call: {
            FuncInfo *fn = symtable_func_lookup(st, n->text);
            if (fn == NULL) {
                return Error_undefined;
            }
            if (!fn->checked && !fn->checking && fn->ast_node > 0) {
                int ce = check_func(tree, fn->ast_node);
                if (ce != Error_ok) {
                    return ce;
                }
            }
            int idx = 0;
            for (int arg = n->left; arg != 0; arg = tree->data[arg].next) {
                int e = check_expr(tree, arg);
                if (e != Error_ok) {
                    return e;
                }
                if (idx < fn->param_count && fn->param_types[idx] != Type_none) {
                   Types exp_t = fn->param_types[idx];
                   Types arg_t = tree->data[arg].type;
                   if (exp_t != arg_t && !(exp_t == Type_double && arg_t == Type_int)) {
                    return Error_argument;
                   }
                }
                idx ++;
            }
            if (idx != fn->param_count) {
                return Error_argument;
            }
            n->type = fn->declared_return;
            if (n->type == Type_none) {
                n->type = fn->inferred_return;
            }
            if (n->type == Type_none) {
                n->type = Type_unit;
            }
            return Error_ok;
        }
        case Ast_id: {
            int e = sem_check_var_usage(st, n->text, &n->type);
            if (e != Error_ok) {
                return e;
            }
            SymbolData d;
            symtable_lookup(st, n->text, &d);
            n->right = d.id;
            return Error_ok;
        }
        case Ast_unary: {
            int e = check_expr(tree, n->right);
            if (e != Error_ok) {
                return e;
            }
            UnaryOp uop = UnaOp_plus;
            if (n->op == Token_minus) {
                uop = UnaOp_minus;
            }
            return sem_check_unary_op(uop, tree->data[n->right].type, &n->type);
        }
        case Ast_binary: {
            int e = check_expr(tree, n->left);
            if (e != Error_ok) {
                return e;
            }
            e = check_expr(tree, n->right);
            if (e != Error_ok) {
                return e;
            }
            return sem_check_binary_op(get_binop(n->op), tree->data[n->left].type, tree->data[n->right].type, &n->type);
        }
        default: return Error_internal;
    }
}

static int check_block(Ast_tree *tree, int block_id, bool push_scope, FuncInfo *cur_fn, bool is_tail) {
    if (block_id <= 0 || block_id > tree->count) {
        return Error_internal;
    }
    if (push_scope && !symtable_scope_push(st)) {
        return Error_internal;
    }
    int stmt = tree->data[block_id].body;
    if (stmt == 0 && is_tail) {
        int e = check_ret_type(cur_fn, Type_unit);
        if (push_scope) {
            symtable_scope_pop(st);
        }
        return e;
    }
    for (; stmt != 0; stmt = tree->data[stmt].next) {
        Ast_struct *s = &tree->data[stmt];
        bool last_in_func = is_tail && (s->next == 0);
        int e = Error_ok;
        if (s->kind == Ast_var) {
            e = check_expr(tree, s->left);
            if (e == Error_ok) {
                Types init_t = tree->data[s->left].type;
                e = sem_check_var_decl(st, s->text, s->is_var != 0, init_t, s->type != Type_none, s->type);
            }
            if (e == Error_ok) {
                SymbolData d;
                symtable_lookup_local(st, s->text, &d);
                s->type = d.type;
                s->right = d.id;
            }
            if (e == Error_ok && last_in_func) {
                e = check_ret_type(cur_fn, Type_unit);
            }
        }
        else if (s->kind == Ast_assign) {
            e = check_expr(tree, s->left);
            if (e == Error_ok) {
                e = sem_check_var_assign(st, s->text, tree->data[s->left].type);
            }
            if (e == Error_ok) {
                SymbolData d;
                symtable_lookup(st, s->text, &d);
                s->type = d.type;
                s->right = d.id;
            }
            if (e == Error_ok && last_in_func) {
                e = check_ret_type(cur_fn, Type_unit);
            }
        }
        else if (s->kind == Ast_expr_stmt) {
            e = check_expr(tree, s->left);
            if (e == Error_ok && last_in_func) {
                e = check_ret_type(cur_fn, tree->data[s->left].type);
            }
        }
        else if (s->kind == Ast_call) {
            e = check_expr(tree, stmt);
           if (e == Error_ok && last_in_func) {
                e = check_ret_type(cur_fn, s->type);
            }
        }
        else if (s->kind == Ast_ret) {
            Types rt = Type_unit;
            if (s->left != 0) {
                e = check_expr(tree, s->left);
                if (e == Error_ok) {
                    rt = tree->data[s->left].type;
                }
            }
            if (e == Error_ok) {
                e = check_ret_type(cur_fn, rt);
            }
        }
        else if (s->kind == Ast_while) {
            e = check_expr(tree, s->left);
            if (e == Error_ok && tree->data[s->left].type != Type_bool) {
                e = Error_type;
            }
            if (e == Error_ok) {
                e = check_block(tree, s->body, true, cur_fn, false);
            }
            if (e == Error_ok && last_in_func) {
                e = check_ret_type(cur_fn, Type_unit);
            }
        }
        else if (s->kind == Ast_if) {
            e = check_expr(tree, s->left);
            if (e == Error_ok && tree->data[s->left].type != Type_bool) {
                e = Error_type;
            }
            if (e == Error_ok) {
                e = check_block(tree, s->body, true, cur_fn, last_in_func);
            }
            if (e == Error_ok) {
                e = check_block(tree, s->other, true, cur_fn, last_in_func);
            }
        }
        if (e != Error_ok) {
            if (push_scope) {
                symtable_scope_pop(st);
            }
            return e;
        }
    }
    if (push_scope) {
        symtable_scope_pop(st);
    }
    return Error_ok;
}

static int check_func(Ast_tree *tree, int f_id) {
    Ast_struct *fn_node = &tree->data[f_id];
    FuncInfo *fn = symtable_func_lookup(st, fn_node->text);
    if (fn == NULL) {
        return Error_internal;
    }
    if (fn->checked) {
        return Error_ok;
    }
    if (!symtable_scope_push(st)) {
        return Error_internal;
    }
    fn->checking = true;
    for (int p = fn_node->left; p != 0; p = tree->data[p].next) {
        SymbolData d = {tree->data[p].type, false, 0};
        if (symtable_insert(st, tree->data[p].text, d, &tree->data[p].right) != Sym_insert_ok) {
            fn->checking = false;
            symtable_scope_pop(st);
            return Error_redefinition;
        }
    }
    int e = check_block(tree, fn_node->body, false, fn, true);
    fn->checking = false;
    fn->checked = true;
    symtable_scope_pop(st);
    if (fn_node->type == Type_none && !fn_node->is_main && fn->inferred_return != Type_none) {
        fn_node->type = fn->inferred_return;
    }
    return e;
}

static void emit_defvars(Ast_tree *tree, int block_id) {
    if (block_id <= 0 || block_id > tree->count) {
        return;
    }
    for (int s = tree->data[block_id].body; s != 0; s = tree->data[s].next) {
        Ast_struct *node = &tree->data[s];
        if (node->kind == Ast_var) {
            code_defvar(node->text, node->right);
        }
        else if (node->kind == Ast_while) {
            emit_defvars(tree, node->body);
        }
        else if (node->kind == Ast_if) {
            emit_defvars(tree, node->body);
            emit_defvars(tree, node->other);
        }
    }
}

static void pop_params(Ast_tree *tree, int p) {
    if (p == 0) {
        return;
    }
    pop_params(tree, tree->data[p].next);
    code_pop_var(tree->data[p].text, tree->data[p].right);
}

static void gen_expr(Ast_tree *tree, int id) {
    Ast_struct *n = &tree->data[id];
    switch (n->kind) {
        case Ast_num:
            clean_num(n->text);
            code_push_int(strtoll(n->text, NULL, 10));
            break;
        case Ast_dec:
            clean_num(n->text);
            code_push_db(strtod(n->text, NULL));
            break;
        case Ast_str:
            code_push_str(n->text);
            break;
        case Ast_unit:
            code_push_nil();
            break;
        case Ast_call: {
            FuncInfo *fn = symtable_func_lookup(st, n->text);
            int idx = 0;
            for (int arg = n->left; arg != 0; arg = tree->data[arg].next) {
                gen_expr(tree, arg);
                if (fn != NULL && idx < fn->param_count &&
                    fn->param_types[idx] == Type_double &&
                    tree->data[arg].type == Type_int) {
                    code_int2floats();
                }
                idx++;
            }
            code_call(n->text);
            break;
        }
        case Ast_id:
            code_push_var(n->text, n->right);
            break;
        case Ast_unary:
            gen_expr(tree, n->right);
            code_unop(n->op, tree->data[n->right].type);
            break;
        case Ast_binary:
            gen_expr(tree, n->left);
            gen_expr(tree, n->right);
            code_binop(n->op, tree->data[n->left].type, tree->data[n->right].type);
            break;
        default: break;
    }
}

static void gen_block(Ast_tree *tree, int block_id, bool keep_last) {
    int stmt = tree->data[block_id].body;
    if (stmt == 0) {
        if (keep_last) {
            code_push_nil();
        }
        return;
    }
    while (stmt != 0) {
        Ast_struct *s = &tree->data[stmt];
        bool is_last = (s->next == 0);
        if (s->kind == Ast_var || s->kind == Ast_assign) {
            gen_expr(tree, s->left);
            if (s->type == Type_double && tree->data[s->left].type == Type_int) {
                code_int2floats();
            }
            code_pop_var(s->text, s->right);
            if (keep_last && is_last) {
                code_push_nil();
            }
        }
        else if (s->kind == Ast_expr_stmt || s->kind == Ast_call) {
            int expr_id = stmt;
            if (s->kind == Ast_expr_stmt) {
                expr_id = s->left;
            }
            gen_expr(tree, expr_id);
            if (keep_last && is_last) {
                if (cur_fout == Type_unit) {
                    code_pop_tmp();
                    code_push_nil();
                }
                else if (cur_fout == Type_double && tree->data[expr_id].type == Type_int) {
                    code_int2floats();
                }
            }
            else {
                code_pop_tmp();
            }
        }
        else if (s->kind == Ast_ret) {
            if (s->left != 0) {
                gen_expr(tree, s->left);
                if (cur_fout == Type_unit) {
                    code_pop_tmp();
                    code_push_nil();
                }
                else if (cur_fout == Type_double && tree->data[s->left].type == Type_int) {
                    code_int2floats();
                }
            }
            else {
                code_push_nil();
            }
            code_return();
            if (keep_last && is_last) {
                code_push_nil();
            }
        }
        else if (s->kind == Ast_while) {
            int lbl = code_next_label();
            code_label("while_start", lbl);
            gen_expr(tree, s->left);
            code_jump_if_false("while_end", lbl);
            gen_block(tree, s->body, false);
            code_jump("while_start", lbl);
            code_label("while_end", lbl);
            if (keep_last && is_last) {
                code_push_nil();
            }
        }
        else if (s->kind == Ast_if) {
            int lbl = code_next_label();
            gen_expr(tree, s->left);
            code_jump_if_false("if_else", lbl);
            gen_block(tree, s->body, keep_last && is_last);
            code_jump("if_end", lbl);
            code_label("if_else", lbl);
            gen_block(tree, s->other, keep_last && is_last);
            code_label("if_end", lbl);
        }
        stmt = s->next;
    }
}

int generate(Ast_tree *tree) {
    if (tree == NULL || tree->root <= 0) {
        return Error_internal;
    }
    st = symtable_init();
    if (st == NULL) {
        return Error_internal;
    }
    init_builtins();

    const char *main_name = NULL;
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        Ast_struct *fn_node = &tree->data[f];
        int pcount = 0;
        for (int p = fn_node->left; p != 0; p = tree->data[p].next) {
            pcount++;
        }
        if (fn_node->is_main) {
            if (main_name != NULL) {
                symtable_free(st);
                return Error_redefinition;
            }
            if (pcount > 0) {
                symtable_free(st);
                return Error_argument;
            }
            if (fn_node->type != Type_none && fn_node->type != Type_unit) {
                symtable_free(st);
                return Error_type;
            }
            main_name = fn_node->text;
        }
        FuncInfo *fn = add_func(fn_node->text, fn_node->type, pcount, f);
        if (fn == NULL) {
            symtable_free(st);
            return Error_redefinition;
        }
        int idx = 0;
        for (int p = fn_node->left; p != 0; p = tree->data[p].next) {
            fn->param_types[idx++] = tree->data[p].type;
        }
    }
    if (main_name == NULL) {
        symtable_free(st);
        return Error_undefined;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
            if ((pass == 0 && !tree->data[f].is_main) ||
                (pass == 1 && tree->data[f].is_main)) {
                int e = check_func(tree, f);
                if (e != Error_ok) {
                    symtable_free(st);
                    return e;
                }
            }
        }
    }
    code_init(stdout);
    code_start();

    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        Ast_struct *fn = &tree->data[f];
        cur_fout = Type_unit;
        if (fn->type != Type_none) {
            cur_fout = fn->type;
        }

        code_fbegin(fn->text);
        for (int p = fn->left; p != 0; p = tree->data[p].next) {
            code_defvar(tree->data[p].text, tree->data[p].right);
        }
        emit_defvars(tree, fn->body);
        pop_params(tree, fn->left);
        gen_block(tree, fn->body, true);
        code_fend();
    }
    code_end(main_name);
    symtable_free(st);
    return Error_ok;
}