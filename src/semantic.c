#include "semantic.h"
#include <stdlib.h>
#include <stdio.h>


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
int sem_check_var_decl(symtable_t *st, const char *name, bool is_mutable, SymbolType initializer_type, bool has_declared_type, SymbolType declared_type) {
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

  Sym_insert_result ins = symtable_insert(st, name, new_var, NULL);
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
                         SymbolType expr_type) {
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
  return Error_ok;
}

// Variable read / usage check
int sem_check_var_usage(symtable_t *st, const char *name,
                        SymbolType *out_type) {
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
