/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include "generator.h"
#include "codegen.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"
#include <stdlib.h>

static symtable_t *st = NULL;
static Types cur_fout = Type_unit;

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

static int check_block(Ast_tree *tree, int block_id, bool push_scope) {
    if (block_id <= 0 || block_id > tree->count) {
        return Error_internal;
    }
    if (push_scope && !symtable_scope_push(st)) {
        return Error_internal;
    }
    for (int stmt = tree->data[block_id].body; stmt != 0; stmt = tree->data[stmt].next) {
        Ast_struct *s = &tree->data[stmt];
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
        }
        else if (s->kind == Ast_expr_stmt) {
            e = check_expr(tree, s->left);
        }
        else if (s->kind == Ast_ret && s->left != 0) {
            e = check_expr(tree, s->left);
        }
        else if (s->kind == Ast_while) {
            e = check_expr(tree, s->left);
            if (e == Error_ok) {
                e = check_block(tree, s->body, true);
            }
        }
        else if (s->kind == Ast_if) {
            e = check_expr(tree, s->left);
            if (e == Error_ok) {
                e = check_block(tree, s->body, true);
            }
            if (e == Error_ok) {
                e = check_block(tree, s->other, true);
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
        else if (s->kind == Ast_expr_stmt) {
            gen_expr(tree, s->left);
            if (keep_last && is_last) {
                if (cur_fout == Type_unit) {
                    code_pop_tmp();
                    code_push_nil();
                }
                else if (cur_fout == Type_double && tree->data[s->left].type == Type_int) {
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
    const char *main_name = NULL;
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        if (tree->data[f].is_main && tree->data[f].text != NULL) {
            main_name = tree->data[f].text;
            break;
        }
    }
    if (main_name == NULL) {
        return Error_undefined;
    }
    st = symtable_init();
    if (st == NULL) {
        return Error_internal;
    }
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        if (!symtable_scope_push(st)) {
            symtable_free(st);
            return Error_internal;
        }
        int e = check_block(tree, tree->data[f].body, false);
        symtable_scope_pop(st);
        if (e != Error_ok) {
            symtable_free(st);
            return e;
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
        emit_defvars(tree, fn->body);
        gen_block(tree, fn->body, true);
        code_fend();
    }
    code_end(main_name);
    symtable_free(st);
    return Error_ok;
}