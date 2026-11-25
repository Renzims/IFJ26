#define _POSIX_C_SOURCE 200809L
#include "semantic.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define BUILTIN_MAX_PARAMS 3

typedef struct{
	const char* name;
	int param_count;
	SymbolType params[BUILTIN_MAX_PARAMS]; // Type_none == Any
	SymbolType result;
}BuiltinSignature;

typedef struct {
	Ast_tree *tree;
	symtable_t *st;
	FuncInfo *curr;
	FuncInfo *main_fn;
	int main_count;
}SemCtx;

typedef struct {
	SymbolType type;
	bool falls_through;
	bool tail_if;	// last reachable statement is an if
	bool tail_all_return;	// if tail_if: every branch returns
	bool tail_all_unit;	// if tail_if: every branch result is Unit
}StmtResult;
static bool is_declarable_type(SymbolType type);
static int check_stmt(SemCtx *ctx, int stmt_id, StmtResult *out);
static int check_call(SemCtx *ctx, int call_id, SymbolType *out_type);
static int check_function(SemCtx *ctx, FuncInfo *fn);
static int walk_calls_in_function(SemCtx *ctx, FuncInfo *fn,
		        FuncInfo **stack, int callee_depth);

static const BuiltinSignature builtin_signatures[]={
	{"print",	 1, {Type_none},			Type_unit},
	{"readLine",	 0, {Type_none},			Type_string},
	{"readInt",	 0, {Type_none},			Type_int},
	{"readDouble",	 0, {Type_none},			Type_double},
	{"readBoolean",  0, {Type_none},			Type_bool},
	{"toStr",	 1, {Type_none},			Type_string},
	{"toInt",	 1, {Type_double},			Type_int},
	{"strLength",	 1, {Type_string},			Type_int},
	{"subStr",	 3, {Type_string, Type_int, Type_int}, 	Type_string},
	{"ord",		 2, {Type_string, Type_int},		Type_int},
	{"chr",		 1, {Type_int},				Type_string}
};

static const BuiltinSignature *find_builtin(const char *name){
	if(name == NULL)
		return NULL;
	for(size_t i = 0;
			i < sizeof(builtin_signatures)/sizeof(builtin_signatures[0]);
			i++){
		if(strcmp(name, builtin_signatures[i].name) == 0)
			return &builtin_signatures[i];
	}
	return NULL;
}

static SymbolType function_result_type(const FuncInfo *fn) {
	    if (fn->has_declared_return)
		            return fn->declared_return;
	        if (fn->return_known)
			        return fn->inferred_return;
		    return Type_none;
}
static bool is_builtin_name(const char *name){
	return find_builtin(name) != NULL;
}

static int token_to_binop(Token token, BinaryOp *out){
	switch(token){
		case Token_plus:
			*out = BinOp_add;
			break;
		case Token_minus:
			*out = BinOp_sub;
			break;
		case Token_star:
			*out = BinOp_mul;
			break;
		case Token_slash:
			*out = BinOp_div;
			break;
		case Token_less:
			*out = BinOp_lt;
			break;
		case Token_less_equal:
			*out = BinOp_le;
			break;
		case Token_greater:
			*out = BinOp_gt;
			break;
		case Token_greater_equal:
			*out = BinOp_ge;
			break;
		case Token_equal:
			*out = BinOp_eq;
			break;
		case Token_not_equal:
			*out = BinOp_neq;
			break;
	        case Token_and:
			*out = BinOp_and;
			break;
		case Token_or:
			*out = BinOp_or;
			break;
		default:
			return Error_internal;
	}
	return Error_ok;
}

static int token_to_unop(Token token, UnaryOp *out){
	switch(token){
		case Token_plus:
			*out = UnaOp_plus;
			break;
		case Token_minus:
			*out = UnaOp_minus;
			break;
		case Token_not:
			*out = UnaOp_not;
			break;
		default:
			return Error_internal;
	}
	return Error_ok;
}

static int check_function_deps(SemCtx *ctx, FuncInfo *fn, FuncInfo **stack, int depth){
	if(fn->checked)
		return Error_ok;

	if(fn->checking){
		// Back edge
		for(int i = 0; i < depth; i++){
			if(stack[i] == fn){
				for(int j = i; j < depth; j++)
					if(!stack[j]->has_declared_return)
						return Error_type;
				return Error_ok;
			}
		}
		return Error_internal;
	}

	fn->checking = true;
	stack[depth] = fn;
	int e = walk_calls_in_function(ctx, fn, stack, depth + 1);
	fn->checking = false;
	if(e != Error_ok)
		return e;
	return check_function(ctx, fn);
}
static int check_main_header(SemCtx *ctx){
	if(ctx->main_count == 0)
		return Error_undefined;
	if(ctx->main_count > 1)
		return Error_redefinition;
	if(ctx->main_fn->param_count != 0)
		return Error_argument;
	if(ctx->main_fn->has_declared_return &&
			ctx->main_fn->declared_return != Type_unit)
		return Error_type;
	return Error_ok;
}

static int collect_functions(SemCtx *ctx){
	Ast_tree *tree = ctx->tree;
	if(tree == NULL || tree->root <= 0 || tree->root > tree->count){
		return Error_internal;
	}
	Ast_struct *root_node = &tree->data[tree->root];
	if(root_node->kind != Ast_prog)
		return Error_internal;
	int decl_id = root_node->body;
	while (decl_id > 0 && decl_id <= tree->count){
		Ast_struct *decl = &tree->data[decl_id];
		int next = decl->next;
		if(decl->kind != Ast_func)
			return Error_internal;
		else{

			if(decl->text == NULL){
				return Error_internal;
			}

			char *func_name = strdup(decl->text);
			if(func_name == NULL)
				return Error_internal;
		
			int param_count = 0;
			for(int p = decl->left; p > 0 && p <= tree->count; p = tree->data[p].next){
				if(tree->data[p].kind != Ast_param){
					free(func_name);
					return Error_internal;
				}
				param_count++;
			}

			if(is_builtin_name(decl->text)){
				free(func_name);
				return Error_redefinition;
			}
			

			FuncInfo *fn = calloc(1, sizeof(*fn));
			if(fn == NULL){
				free(func_name);
				return Error_internal;
			}

			fn->name = func_name;
			fn->ast_node = decl_id;
			fn->line = decl->line;
			fn->column = decl->column;
			fn->is_main = (decl->is_main != 0);

				
			fn->declared_return = decl->type;
			fn->inferred_return = Type_none;
			fn->has_declared_return = (fn->declared_return != Type_none);
			fn->return_known = false;
			if(fn->has_declared_return && !is_declarable_type(fn->declared_return)){
				symtable_func_free(fn);
				return Error_type;
			}

			fn->param_count = param_count;

			if(param_count > 0){
				fn->param_names = calloc(param_count, sizeof(char*));
				fn->param_types = calloc(param_count, sizeof(SymbolType));
				if(fn->param_names == NULL){
					symtable_func_free(fn);
					return Error_internal;
				}
				if(fn->param_types == NULL){
					symtable_func_free(fn);
					return Error_internal;
				}

				int idx = 0;
				for(int p = decl->left; p > 0 && p <= tree->count; p = tree->data[p].next){
					Ast_struct *param = &tree->data[p];
					char *pname = strdup(param->text);
					if(pname == NULL){
						symtable_func_free(fn);
						return Error_internal;
					}

					for(int prev = 0; prev < idx; prev++){
						if(strcmp(fn->param_names[prev], pname) == 0){
							free(pname);
							symtable_func_free(fn);
							return Error_redefinition;
						}
					}
					if(!is_declarable_type(param->type)){
						free(pname);
						symtable_func_free(fn);
						return Error_type;
					}
					fn->param_names[idx] = pname;
					fn->param_types[idx] = param->type;
					idx++;
				}
			}
			Sym_insert_result ins = symtable_func_insert(ctx->st, fn);
			if(ins == Sym_insert_duplicate){
				symtable_func_free(fn);
				return Error_redefinition;
			}
			if(ins != Sym_insert_ok){
				symtable_func_free(fn);
				return Error_internal;
			}

			if(fn->is_main){
				ctx->main_count++;
				ctx->main_fn = fn;
			}

		}
		decl_id = next;
	}
	return Error_ok;
}
			



static bool is_numeric(SymbolType t){
	return t == Type_int || t == Type_double;
}

static SymbolType promote_numeric(SymbolType a, SymbolType b){
	return (a == Type_double || b == Type_double) ? Type_double : Type_int;
}


static bool is_declarable_type(SymbolType type){
	return (type == Type_int || type == Type_double || type == Type_string
			|| type == Type_unit || type == Type_bool);
}

static bool is_assignable(SymbolType declared_type, SymbolType initializer_type){
	return ((declared_type == initializer_type) ||
		       	(declared_type == Type_double && initializer_type == Type_int));
}

static int check_block_contents(SemCtx *ctx, int block_id, StmtResult *out){
	if(ctx == NULL || out == NULL ||
			block_id <= 0 || block_id > ctx->tree->count)
		return Error_internal;
	Ast_struct *block = &ctx->tree->data[block_id];
	if(block->kind != Ast_block)
		return Error_internal;
	StmtResult res = {.type = Type_unit, .falls_through = true};
	bool reachable = true;

	for(int id = block->body; id != 0; id = ctx->tree->data[id].next){
		StmtResult one = {.type = Type_unit, .falls_through = true};
		int e = check_stmt(ctx, id, &one);	// Still check unreachable code
		if(e != Error_ok)
			return e;
		if(reachable){
			res = one;
			if(!one.falls_through)
				reachable = false;
		}
	}
	if(!reachable){
		res.falls_through = false;
		res.tail_if = false;
		res.tail_all_return = false;
		res.tail_all_unit = false;
	}
	*out = res;
	return Error_ok;
}

static int finish_function_result(FuncInfo *fn, const StmtResult *body){
	if(fn->has_declared_return){
		if(fn->declared_return == Type_unit)
			return Error_ok;	// value discarded
		if(!body->falls_through)
			return Error_ok;	// All paths return
		if(body->tail_if)
			return Error_type;	// non-Unit tail if must return in all branches
		if(!is_assignable(fn->declared_return, body->type))
			return Error_type;	// Covers unit tail, String/Int mismatch, etc.
		return Error_ok;
	}
	// No declared return - infer
	if(body->tail_if){
		if(!body->tail_all_unit)
			return Error_type;
		fn->inferred_return = Type_unit;
	}
	else{
		if(!body->falls_through)
			return Error_type;	//defensive: return was already rejected
		if(!is_declarable_type(body->type))
			return Error_type;	// Bool/None cannot be inferred
		fn->inferred_return = body->type;
	}
	fn->return_known = true;
	if(fn->is_main && fn->inferred_return != Type_unit)
		return Error_type;	// Mains' effective result must be Unit
	return Error_ok;
}


static int check_expr(SemCtx *ctx, int expr_id, SymbolType *out_type){
	if(ctx == NULL || out_type == NULL ||
			expr_id <= 0 || expr_id > ctx->tree->count)
		return Error_internal;
	Ast_struct *node = &ctx->tree->data[expr_id];
	SymbolType result = Type_none;
	int e = Error_ok;
	switch(ctx->tree->data[expr_id].kind){
		case Ast_num:
			result = Type_int;
			break;
		case Ast_dec:
			result = Type_double;
			break;
		case Ast_str:
			result = Type_string;
			break;
		case Ast_unit:
			result = Type_unit;
			break;
	        case Ast_bool:
			result = Type_bool;
			break;
		case Ast_id:{
			int symbol_id = 0;
			e = sem_check_var_usage(ctx->st, node->text, &result, &symbol_id);
			if(e != Error_ok)
				return e;
			node->symbol_id = symbol_id;
			break;
			    }
		case Ast_binary:{
			SymbolType left, right;
			e = check_expr(ctx, node->left, &left);
			if(e != Error_ok)
				return e;
			e = check_expr(ctx, node->right, &right);
			if(e != Error_ok)
				return e;
			BinaryOp op;
			e = token_to_binop(node->op, &op);
			if(e != Error_ok)
				return e;
			e = sem_check_binary_op(op, left, right, &result);
			if(e != Error_ok)
				return e;
			break;	
				
				}
		case Ast_unary:{
			       SymbolType operand;
			       e = check_expr(ctx, node->right, &operand);
			       if(e != Error_ok)
				       return e;
			       UnaryOp op;
			       e = token_to_unop(node->op, &op);
			       if(e != Error_ok)
				       return e;
			       e = sem_check_unary_op(op, operand, &result);
			       if(e != Error_ok)
				       return e;
			       break;
			       
			       }
		case Ast_call:{
			e = check_call(ctx, expr_id, &result);
			if(e != Error_ok)
				return e;
			break;
       	      }
		default:
			return Error_internal;


			
	}
	node->type = result;
	*out_type = result;
	return Error_ok;

}

static int check_call(SemCtx *ctx, int call_id, SymbolType *out_type){
	if(ctx == NULL || out_type == NULL ||
			call_id <= 0 || call_id > ctx->tree->count)
		return Error_internal;

	Ast_struct *call = &ctx->tree->data[call_id];
	if(call->kind != Ast_call || call->text == NULL)
		return Error_internal;

	if(call->op == Token_dot){
		SymbolType recv = Type_none;
		int e = check_expr(ctx, call->left, &recv);
		if(e != Error_ok)
			return e;
		if(recv == Type_none)
			return Error_type;
		if(strcmp(call->text, "toString") == 0){
			*out_type = Type_string;
		}
		else if(strcmp(call->text, "toInt") == 0){
			if(recv != Type_double)
				return Error_type;
			*out_type = Type_int;
		}
		else if(strcmp(call->text, "floor") == 0){
			if(recv != Type_double)
				return Error_type;
			*out_type = Type_double;
		}
		else if(strcmp(call->text, "length") == 0){
			if(recv != Type_string)
				return Error_type;
			*out_type = Type_int;
		}
		else{
			return Error_type;
		}
		call->type = *out_type;
		return Error_ok;
	}

	FuncInfo *fn = symtable_func_lookup(ctx->st, call->text);
	const BuiltinSignature *builtin = find_builtin(call->text);

	if(fn == NULL && builtin == NULL){
		fprintf(stderr, "Semantic Error: undefined function '%s'.\n", call->text);
		return Error_undefined;
	}

	int expected = (fn != NULL) ? fn->param_count : builtin->param_count;

	// Count arguments
	int count = 0;
	for(int arg = call->left; arg != 0; arg = ctx->tree->data[arg].next){
		if(arg <= 0 || arg > ctx->tree->count)
			return Error_internal;
		count++;
	}

	if(count != expected){
		fprintf(stderr, "Semantic Error: wrong number of arguments for '%s'.\n",
				call->text);
		return Error_argument;
	}

	int index = 0;
	for(int arg = call->left; arg != 0; arg = ctx->tree->data[arg].next, index++){
		SymbolType arg_type = Type_none;
		int e = check_expr(ctx, arg, &arg_type);
		if(e != Error_ok)
			return e;

		SymbolType param_type = (fn != NULL)
			? fn->param_types[index]
			: builtin->params[index];

		bool compatible;
		if(param_type == Type_none){
			compatible = is_declarable_type(arg_type);
		}
		else{
			// Int -> double
			compatible = is_assignable(param_type, arg_type);
		}
		if(!compatible){
			fprintf(stderr, "Semantic Error: argument %d of '%s' has incompatible type.\n",
					index + 1, call->text);
			return Error_argument;
		}
	}

	if(fn != NULL){
		*out_type = function_result_type(fn);
		if(*out_type == Type_none)
			return Error_internal;
	}
	else
		*out_type = builtin->result;
	return Error_ok;
	
}

static int check_stmt(SemCtx *ctx, int stmt_id, StmtResult *out){
	if(ctx == NULL || out == NULL || stmt_id <= 0 || stmt_id > ctx->tree->count)
		return Error_internal;

	out->falls_through = true;
	out->tail_if = false;
	out->tail_all_return = false;
	out->tail_all_unit = false;
	out->type = Type_unit;
	Ast_struct *node = &ctx->tree->data[stmt_id];
	int e = 0;
        SymbolType out_type;
	int symbol_id = 0;
	switch(node->kind){
		case Ast_var:{
			e = check_expr(ctx, node->left, &out_type);
			if(e != Error_ok)
				return e;
			
			e = sem_check_var_decl(ctx->st, node->text, node->is_var != 0,
				       	out_type, node->type != Type_none,
				       	node->type, &symbol_id);
			if(e != Error_ok)
				return e;
			node->symbol_id = symbol_id;
			if(node->type == Type_none)
				node->type = out_type;
			return Error_ok;
			     }
		case Ast_assign:{
			e = check_expr(ctx, node->left, &out_type);
			if(e != Error_ok)
				return e;
			e = sem_check_var_assign(ctx->st, node->text, out_type, &symbol_id);
			if(e != Error_ok)
				return e;
			node->symbol_id = symbol_id;
			return Error_ok;
				}
 			
		case Ast_expr_stmt:{
			e = check_expr(ctx, node->left, &out_type);
			if(e != Error_ok)
				return e;
			out->type = out_type;
			return Error_ok;
				   }
		case Ast_call:{
			e = check_call(ctx, stmt_id, &out_type);
			if(e != Error_ok)
				return e;
			out->type = out_type;
			node->type = out_type;

			return Error_ok;
			      }
		case Ast_ret:{
			SymbolType ret_type = Type_unit;
                        if(node->left > 0){
		   	     e = check_expr(ctx, node->left, &out_type);
			     if(e != Error_ok)
			 	    return e;
			     ret_type = out_type;
			 }
			 if(ctx->curr == NULL)
				 return Error_internal;
			 if(!ctx->curr->has_declared_return)
				 return Error_type;	// Any return requires epxlicit return type

			 if(node->left == 0){
				 if(ctx->curr->declared_return != Type_unit)
					 return Error_type; // bare return only in Unit
			 }
		
		 	else if(ctx->curr->declared_return == Type_unit){
			if(!is_declarable_type(ret_type))		
				return Error_type;	// Value is discarded, but no Bool
			}
			 else if(!is_assignable(ctx->curr->declared_return, ret_type))
				 return Error_type;

			 out->type = Type_unit;

    			 out->falls_through = false;

			 return Error_ok;
		}
		case Ast_if:{
			e = check_expr(ctx, node->left, &out_type);
			if(e != Error_ok)
				return e;
			if(out_type != Type_bool)
				return Error_type;
			StmtResult body_res = {.falls_through = true, .type = Type_unit};
			if(!symtable_scope_push(ctx->st))
				return Error_internal;
			if(node->body > 0){
				e = check_block_contents(ctx, node->body, &body_res);
				if(e != Error_ok){
					symtable_scope_pop(ctx->st);
					return e;
				}
			}
			symtable_scope_pop(ctx->st);
			StmtResult other_res = {.falls_through = true, .type = Type_unit};
			if(!symtable_scope_push(ctx->st))
				return Error_internal;
			if(node->other > 0){
				e = check_block_contents(ctx, node->other, &other_res);
				if(e != Error_ok){
					symtable_scope_pop(ctx->st);
					return e;
				
				}
			}
			symtable_scope_pop(ctx->st);
			out->type = Type_unit;
			out->falls_through = (body_res.falls_through || other_res.falls_through);
			out->tail_if = true;
			out->tail_all_return = !body_res.falls_through && !other_res.falls_through;
			out->tail_all_unit = body_res.falls_through && other_res.falls_through &&
				body_res.type == Type_unit && other_res.type == Type_unit;

	                return Error_ok;
			    }

		case Ast_while:{
			       e = check_expr(ctx, node->left, &out_type);
			       if(e != Error_ok)
				       return e;
			       if(out_type != Type_bool){
				       return Error_type;
			       }
			       StmtResult body_res = {.falls_through = true, .type = Type_unit};
			       if(!symtable_scope_push(ctx->st))
				       return Error_internal;
			       if(node->body != 0){
				       e = check_block_contents(ctx, node->body, &body_res);
				       if(e != 0){
					       symtable_scope_pop(ctx->st);
					       return e;
				       }
			       }
			       symtable_scope_pop(ctx->st);
			       out->falls_through = true;
			       return Error_ok;
	       }
		default:
			       return Error_internal;
	}
	
}
static int check_function(SemCtx *ctx, FuncInfo *fn){
	if(fn->checked)
		return Error_ok;
	if(!symtable_scope_push(ctx->st))
		return Error_internal;
	Ast_struct *func = &ctx->tree->data[fn->ast_node];
	int param_id = func->left;
	for(int i = 0; i < fn->param_count;
		       	i++, param_id = ctx->tree->data[param_id].next){
		SymbolData sd = {
			.type = fn->param_types[i],
			.is_mutable = false,
			.id = 0
		};
		int symbol_id;
		Sym_insert_result r =
			symtable_insert(ctx->st, fn->param_names[i], sd, &symbol_id);
		if(r != Sym_insert_ok){
			symtable_scope_pop(ctx->st);
			return (r == Sym_insert_duplicate) ? Error_redefinition : Error_internal;
		}
		ctx->tree->data[param_id].symbol_id = symbol_id;
	}
	FuncInfo *prev = ctx->curr;
	ctx->curr = fn;
	fn->checking = true;
	StmtResult body = {.type = Type_unit, .falls_through = false};
	int e = check_block_contents(ctx, func->body, &body);
	if(e == Error_ok)
		e = finish_function_result(fn, &body);
	fn->checking = false;
	if(e == Error_ok)
		fn->checked = true;
	symtable_scope_pop(ctx->st);
	ctx->curr = prev;
	return e;
}

static int check_deps_expr(SemCtx *ctx, int id,
        FuncInfo **stack, int callee_depth){
    if(id <= 0 || id > ctx->tree->count)
        return Error_ok;
    Ast_struct *node = &ctx->tree->data[id];
    int e;
    switch(node->kind){
        case Ast_call:{
            FuncInfo *callee = symtable_func_lookup(ctx->st, node->text);
            if(callee != NULL){
                e = check_function_deps(ctx, callee, stack, callee_depth);
                if(e != Error_ok)
                    return e;
            }
            for(int arg = node->left; arg != 0;
                    arg = ctx->tree->data[arg].next){
                e = check_deps_expr(ctx, arg, stack, callee_depth);
                if(e != Error_ok)
                    return e;
            }
            return Error_ok;
        }
        case Ast_unary:
            return check_deps_expr(ctx, node->right, stack, callee_depth);
        case Ast_binary:
            e = check_deps_expr(ctx, node->left, stack, callee_depth);
            if(e != Error_ok)
                return e;
            return check_deps_expr(ctx, node->right, stack, callee_depth);
        default:
            return Error_ok;
    }
}

static int check_deps_block(SemCtx *ctx, int block_id,
        FuncInfo **stack, int callee_depth);

static int check_deps_stmt(SemCtx *ctx, int id,
        FuncInfo **stack, int callee_depth){
    if(id <= 0 || id > ctx->tree->count)
        return Error_internal;
    Ast_struct *node = &ctx->tree->data[id];
    int e;
    switch(node->kind){
        case Ast_var:
        case Ast_assign:
        case Ast_expr_stmt:
        case Ast_ret:
            return check_deps_expr(ctx, node->left, stack, callee_depth);
        case Ast_call:
            return check_deps_expr(ctx, id, stack, callee_depth);
        case Ast_if:
            e = check_deps_expr(ctx, node->left, stack, callee_depth);
            if(e != Error_ok)
                return e;
            e = check_deps_block(ctx, node->body, stack, callee_depth);
            if(e != Error_ok)
                return e;
	    if(node->other > 0){
	            e = check_deps_block(ctx, node->other, stack, callee_depth);
		    if(e != Error_ok)
			    return e;
	    }
	    return Error_ok;
        case Ast_while:
            e = check_deps_expr(ctx, node->left, stack, callee_depth);
            if(e != Error_ok)
                return e;
            return check_deps_block(ctx, node->body, stack, callee_depth);
        case Ast_block:
            return check_deps_block(ctx, id, stack, callee_depth);
        default:
            return Error_internal;
    }
}

static int check_deps_block(SemCtx *ctx, int block_id,
        FuncInfo **stack, int callee_depth){
    if(block_id <= 0 || block_id > ctx->tree->count)
        return Error_internal;
    Ast_struct *block = &ctx->tree->data[block_id];
    if(block->kind != Ast_block)
        return Error_internal;
    for(int id = block->body; id != 0; id = ctx->tree->data[id].next){
        int e = check_deps_stmt(ctx, id, stack, callee_depth);
        if(e != Error_ok)
            return e;
    }
    return Error_ok;
}

static int walk_calls_in_function(SemCtx *ctx, FuncInfo *fn,
        FuncInfo **stack, int callee_depth){
    Ast_struct *func = &ctx->tree->data[fn->ast_node];
    return check_deps_block(ctx, func->body, stack, callee_depth);
}

static int check_all_functions(SemCtx *ctx){
    Ast_struct *root = &ctx->tree->data[ctx->tree->root];
    int fn_count = 0;
    for(int id = root->body; id != 0; id = ctx->tree->data[id].next)
        fn_count++;
    if(fn_count == 0)
        return Error_ok;

    FuncInfo **stack = calloc((size_t)fn_count, sizeof(*stack));
    if(stack == NULL)
        return Error_internal;

    int e = Error_ok;
    for(int id = root->body; id != 0; id = ctx->tree->data[id].next){
        Ast_struct *decl = &ctx->tree->data[id];
        if(decl->kind != Ast_func){
            e = Error_internal;
            break;
        }
        FuncInfo *fn = symtable_func_lookup(ctx->st, decl->text);
        if(fn == NULL){
            e = Error_internal;
            break;
        }
        e = check_function_deps(ctx, fn, stack, 0);
        if(e != Error_ok)
            break;
    }
    free(stack);
    return e;
}

// When parse r encounters a declaration statement
int sem_check_var_decl(symtable_t *st, const char *name, bool is_mutable, SymbolType initializer_type, bool has_declared_type, SymbolType declared_type, int *out_symbol_id) {
  SymbolData existing;
  
  if(!st || !name){
	  return Error_internal;
  }
  // Err4: Redefinition inside the exact same local scope block level
  if (symtable_lookup_local(st, name, &existing)) {
    fprintf(stderr, "Semantic Error: Variable '%s' redefined in this scope.\n",
            name);
    return Error_redefinition;
  }


  SymbolType effective_type;

  // Declared type
  if(has_declared_type){
	  if(!is_declarable_type(declared_type)){
		  fprintf(stderr, "Semantic Error: If type is declared, it must be declarable\n");
		  return Error_type;
	  }
	  if(!is_assignable(declared_type, initializer_type)){
		  fprintf(stderr, "Semantic Error: if type is declared, initializer type should be same or implicitly convert\n");
		  return Error_type;
	  }
	  effective_type = declared_type;
  }
  // Inference
  else{
	  if(!is_declarable_type(initializer_type)){
		  fprintf(stderr, "Semantic Error: Cannot infer a non-declarable type\n");
		  return Error_type;
	  }
	  effective_type = initializer_type;
  }


  // Set up initial symbol details
  SymbolData new_var;
  new_var.type = effective_type;
  new_var.is_mutable = is_mutable;
  new_var.id = 0;

  Sym_insert_result ins = symtable_insert(st, name, new_var, out_symbol_id);
  if(ins == Sym_insert_duplicate){
	  fprintf(stderr, "Semantic Error: variable '%s' redefined\n", name);
	  return Error_redefinition;
  }
  if(ins == Sym_insert_nomem || ins == Sym_insert_no_scope){
	  fprintf(stderr, "Semantic Error: symtable_insert failed\n");
	  return Error_internal;
  }
  return Error_ok;
}

// Called when writing data to an indentifier
int sem_check_var_assign(symtable_t *st, const char *name,
                         SymbolType expr_type, int *out_symbol_id) {
  SymbolData var_data;

  // Err 3: Cannot assign to a var that doesn't exist
  if (!symtable_lookup(st, name, &var_data)) {
    fprintf(stderr, "Semantic Error: Assigning to undefined variable '%s'.\n",
            name);
    return Error_undefined;
  }

  // Err 7: Immutable type
  if (!var_data.is_mutable) {
    fprintf(stderr, "Semantic Error: Data type is immutable\n");
    return Error_immutable;
  }

  // Err 6:
  if(!is_assignable(var_data.type, expr_type)){
	  fprintf(stderr, "Semantic Error: Expression type not assignable\n");
	  return Error_type;
  }


  // Success
  if(out_symbol_id != NULL)
	  *out_symbol_id = var_data.id;
  return Error_ok;
}

// Variable read / usage check
int sem_check_var_usage(symtable_t *st, const char *name,
                        SymbolType *out_type, int *out_symbol_id) {
  SymbolData var_data;
  if(!out_type){
	  fprintf(stderr, "Semantic Error: out_type is NULL\n");
	  return Error_internal;
  }

  // Err 3: Look up var across all parent/local scope layers
  if (!symtable_lookup(st, name, &var_data)) {
    fprintf(stderr, "Semantic Error: Using undefined variable '%s'.\n", name);
    return Error_undefined;
  }
  *out_type = var_data.type;
  if(out_symbol_id != NULL)
	  *out_symbol_id = var_data.id;
  return Error_ok;
}

// Expressions and mathematical ops check
// Evals binary rules
int sem_check_binary_op(BinaryOp op, SymbolType left, SymbolType right,
		SymbolType *out){
	if(!out){
		fprintf(stderr, "Semantic Error: out == NULL\n");
		return Error_internal;
	}
	if(left == Type_none || right == Type_none){
		fprintf(stderr, "Semantic Error: Symbol of type none\n");
		return Error_type;
	}

	switch(op){
		case BinOp_add:
			if(is_numeric(left) && is_numeric(right)){
				*out = promote_numeric(left, right);
				return Error_ok;
			}
			if(left == Type_string && right == Type_string){
				*out = Type_string;
				return Error_ok;
			}
			return Error_type;
		case BinOp_sub:
		case BinOp_mul:
		case BinOp_div:
			if(is_numeric(left) && is_numeric(right)){
				*out = promote_numeric(left, right);
				return Error_ok;
			}
			return Error_type;
		case BinOp_lt:
		case BinOp_le:
		case BinOp_gt:
		case BinOp_ge:
			if((is_numeric(left) && is_numeric(right)) ||
					(left == Type_string && right == Type_string)){
				*out = Type_bool;
				return Error_ok;
			}
			return Error_type;
		case BinOp_and:
		case BinOp_or:
			if(left == Type_bool && right == Type_bool){
				*out = Type_bool;
				return Error_ok;
			}
			return Error_type;

		case BinOp_eq:
		case BinOp_neq:
			if(left == right ||
					(is_numeric(left) && is_numeric(right))){
				*out = Type_bool;
				return Error_ok;
			}
			return Error_type;
	}

	return Error_internal; // Parser passed seomething it shouldn't
}

int sem_check_unary_op(UnaryOp op, SymbolType operand, SymbolType *out){
	if(!out){
	        fprintf(stderr, "Semantic Error: out == NULL\n");
	        return Error_internal;
	}
	if(operand == Type_none){
                fprintf(stderr, "Semantic Error: Symbol of type none\n");
                return Error_type;
        }
	switch(op){
		case UnaOp_plus:
		case UnaOp_minus:
			if(is_numeric(operand)){
				*out = operand;
				return Error_ok;
			}
			return Error_type;
		case UnaOp_not:
			if(operand == Type_bool){
				*out = Type_bool;
				return Error_ok;
			}
			return Error_type;
	}
	return Error_internal;
}



int sem_check_program(Ast_tree *tree){
	if(tree == NULL)
		return Error_internal;
	SemCtx ctx = {
		.tree = tree,
		.st = symtable_init()
	};
	if(ctx.st == NULL)
		return Error_internal;
	int e = collect_functions(&ctx);
	if(e == Error_ok)
		e = check_main_header(&ctx);
	if(e == Error_ok)
		e = check_all_functions(&ctx);
	symtable_free(ctx.st);
	return e;
}


