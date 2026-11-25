#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"
#include "error.h"

// Binary operation enum
typedef enum{
	BinOp_add, BinOp_sub, BinOp_mul, BinOp_div,
	BinOp_lt, BinOp_le, BinOp_gt, BinOp_ge,
	BinOp_eq, BinOp_neq,
	BinOp_and, BinOp_or
}BinaryOp;

typedef enum{
	UnaOp_plus, UnaOp_minus, UnaOp_not
}UnaryOp;

// Called by parser
// return 0 when ok, or err code
// Uncomment asi once ast is done
int sem_check_program(Ast_tree *tree);
int sem_check_var_decl(symtable_t *st, const char *name, bool is_mutable, SymbolType initializer_type, bool has_declared_type, SymbolType declared_type, int *out_symbol_id);
int sem_check_var_assign(symtable_t *st, const char *name, SymbolType expr_type, int *out_symbol_id);
int sem_check_var_usage(symtable_t *st, const char *name, SymbolType *out_type, int *out_symbol_id);
int sem_check_binary_op(BinaryOp op, SymbolType left, SymbolType right, SymbolType *out_type);
int sem_check_unary_op(UnaryOp op, SymbolType operand, SymbolType *out_type);



#endif // SEMANTIC_H
