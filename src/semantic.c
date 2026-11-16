#define _POSIX_C_SOURCE 200809L
#include "semantic.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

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

static bool is_builtin_name(const char *name){
	static const char *const builtins[] = {
		"print", "readLine", "readInt", "readDouble",
		"toStr", "toInt", "strLength", "subStr", "ord", "chr"
	};
	if (name == NULL)
		return false;
	for(size_t i = 0; i < sizeof(builtins)/sizeof(builtins[0]); i++){
		if(strcmp(name, builtins[i]) == 0)
			return true;
	}
	return false;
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
			|| type == Type_unit);
}

static bool is_assignable(SymbolType declared_type, SymbolType initializer_type){
	return ((declared_type == initializer_type) ||
		       	(declared_type == Type_double && initializer_type == Type_int));
}

// When parser encounters a declaration statement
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

		case BinOp_eq:
		case BinOp_neq:
			if((left == right && left != Type_bool) ||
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
	symtable_free(ctx.st);
	return e;
}


