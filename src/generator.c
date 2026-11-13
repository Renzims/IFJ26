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

    code_init(stdout);
    code_start();

    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        code_fbegin(tree->data[f].text);
        int b = tree->data[f].body;
        if (b > 0) {
            for (int s = tree->data[b].body; s != 0; s = tree->data[s].next) {
                if (tree->data[s].kind == Ast_expr_stmt) {
                    int e = check_expr(tree, tree->data[s].left);
                    if (e != Error_ok) {
                        return e;
                    }
                    gen_expr(tree, tree->data[s].left);
                    code_pop_tmp();
                }
            }
        }
        code_push_nil();
        code_fend();
    }
    
    code_end(main_name);
    return Error_ok;
}