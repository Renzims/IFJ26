/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include "generator.h"
#include "codegen.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

static Types cur_fout = Type_unit;


//looking for expected parametr type of a function by name and argument index
static Types get_param_type(Ast_tree *tree, const char *name, int idx) {
    if (name == NULL) {
        return Type_none;
    }
    if (strcmp(name, "toInt") == 0 && idx == 0) {
        return Type_double;
    }
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        if (tree->data[f].text != NULL && strcmp(tree->data[f].text, name) == 0) {
            int p = tree->data[f].left;
            for (int i = 0; i < idx && p != 0; i++) {
                p = tree->data[p].next;
            }
            if (p != 0) {
                return tree->data[p].type;
            }
            else {
                return Type_none;
            }
        }
    }
    return Type_none;
}


//looking for declared/inferred type of a local variable by symbol_id
static Types get_var_type(Ast_tree *tree, int sym_id) {
    for (int i = 1; i <= tree->count; i++) {
        if (tree->data[i].kind == Ast_var && tree->data[i].symbol_id == sym_id) {
            return tree->data[i].type;
        }
    }
    return Type_none;
}

//hoist all local variable  definitions to the function prologue
static void emit_defvars(Ast_tree *tree, int block_id) {
    if (block_id <= 0 || block_id > tree->count) {
        return;
    }
    for (int s = tree->data[block_id].body; s != 0; s = tree->data[s].next) {
        Ast_struct *node = &tree->data[s];
        if (node->kind == Ast_var) {
            code_defvar(node->text, node->symbol_id);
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

//pop function arguments from data stack in reverse parameter order
static void pop_params(Ast_tree *tree, int p) {
    if (p == 0) {
        return;
    }
    pop_params(tree, tree->data[p].next);
    code_pop_var(tree->data[p].text, tree->data[p].symbol_id);
}

//parse int literal ignoring underscore separators
static long long parse_int_lit(const char *src) {
    if (src == NULL) {
        return 0;
    }
    size_t len = strlen(src);
    char *buf = malloc(len + 1);
    if (buf == NULL) {
        return strtoll(src, NULL, 10);
    }
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (src[i] != '_') {
            buf[j++] = src[i];
        }
    }
    buf[j] = '\0';
    long long val = strtoll(buf, NULL, 10);
    free(buf);
    return val;
}

//parse double literal ignoring underscore separators and trailing d/D suffix
static double parse_double_lit(const char *src) {
    if (src == NULL) {
        return 0.0;
    }
    size_t len = strlen(src);
    char *buf = malloc(len + 1);
    if (buf == NULL) {
        return strtod(src, NULL);
    }
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (src[i] != '_' && src[i] != 'd' && src[i] != 'D') {
            buf[j++] = src[i];
        }
    }
    buf[j] = '\0';
    double val = strtod(buf, NULL);
    free(buf);
    return val;
}


//emit stack instructions for an expression subtree
static void gen_expr(Ast_tree *tree, int id) {
    Ast_struct *n = &tree->data[id];
    switch (n->kind) {
        case Ast_num:
            code_push_int(parse_int_lit(n->text));
            break;
        case Ast_dec:
            code_push_db(parse_double_lit(n->text));
            break;
        case Ast_str:
            code_push_str(n->text);
            break;
        case Ast_unit:
            code_push_nil();
            break;
	case Ast_bool:
	    code_push_bool(n->op == Token_true);
	    break;
        case Ast_call: {
	    if (n->op == Token_dot) {
	        gen_expr(tree, n->left);
		if (strcmp(n->text, "toString") == 0) {
		    code_call("toStr");
		}
		else if (strcmp(n->text, "toInt") == 0) {
		    code_call("toInt");
		}
		else if (strcmp(n->text, "floor") == 0) {
		    code_call("valmem_floor");
		}
		else if (strcmp(n->text, "length") == 0) {
		    code_call("strLength");
		}
		break;
	    }
            int idx = 0;
            for (int arg = n->left; arg != 0; arg = tree->data[arg].next) {
                gen_expr(tree, arg);
                if (get_param_type(tree, n->text, idx) == Type_double && tree->data[arg].type == Type_int) {
                    code_int2floats();
                }
                idx++;
            }
            code_call(n->text);
            break;
        }
        case Ast_id:
            code_push_var(n->text, n->symbol_id);
            break;
        case Ast_unary:
            gen_expr(tree, n->right);
            code_unop(n->op, tree->data[n->right].type);
            break;
        case Ast_binary:
	    if(n->op == Token_and){
	        int lbl = code_next_label();
		gen_expr(tree, n->left);
		code_jump_if_false("and_false", lbl);
		gen_expr(tree, n->right);
		code_jump("and_end", lbl);
		code_label("and_false", lbl);
		code_push_bool(false);
		code_label("and_end", lbl);
	    }
	    else if(n->op == Token_or){
		    int lbl = code_next_label();
		    gen_expr(tree, n->left);
		    code_jump_if_true("or_true", lbl);
		    gen_expr(tree, n->right);
		    code_jump("or_end", lbl);
		    code_label("or_true", lbl);
		    code_push_bool(true);
		    code_label("or_end", lbl);
	    }
	    else {
		    gen_expr(tree, n->left);
		    gen_expr(tree, n->right);
		    code_binop(n->op, tree->data[n->left].type, tree->data[n->right].type);
	    }
            break;
        default: break;
    }
}

//emit instuctions for a block of statements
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
            Types vtype;
            if (s->kind == Ast_var) {
                vtype = s->type;
            }
            else {
                vtype = get_var_type(tree, s->symbol_id);
            }
            if (vtype == Type_double && tree->data[s->left].type == Type_int) {
                code_int2floats();
            }
            code_pop_var(s->text, s->symbol_id);
            if (keep_last && is_last) {
                code_push_nil();
            }
        }
        else if (s->kind == Ast_expr_stmt || s->kind == Ast_call) {
            int expr_id;
            if (s->kind == Ast_expr_stmt) {
                expr_id = s->left;
            }
            else {
                expr_id = stmt;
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
            if (s->other != 0) {
                gen_block(tree, s->other, keep_last && is_last);
            }
            else if (keep_last && is_last) {
                code_push_nil();
            }
            code_label("if_end", lbl);
        }
        stmt = s->next;
    }
}

//entry point for code generation
int generate(Ast_tree *tree) {
    if (tree == NULL || tree->root <= 0) {
        return Error_internal;
    }

    code_init(stdout);
    code_start();

    const char *main_name = NULL;
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        Ast_struct *fn = &tree->data[f];
        if (fn->is_main) {
            main_name = fn->text;
            cur_fout = Type_unit;
        }
        else {
            cur_fout = fn->type;
        }
        code_fbegin(fn->text);
        for (int p = fn->left; p != 0; p = tree->data[p].next) {
            code_defvar(tree->data[p].text, tree->data[p].symbol_id);
        }
        emit_defvars(tree, fn->body);
        pop_params(tree, fn->left);
        gen_block(tree, fn->body, true);
        code_fend();
    }
    if (main_name == NULL) {
        return Error_undefined;
    }
    
    code_end(main_name);
    return Error_ok;
}
