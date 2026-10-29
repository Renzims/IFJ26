#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symtable.h"
#include "error.h"

// Called by parser
// return 0 when ok, or err code
// Uncomment asi once ast is done
int analyze_semantics(symtable_t *st /*, ast_node_t *ast_root */);
int sem_check_var_decl(symtable_t *st, const char *name, SymbolType type, int arr_size);
int sem_check_var_assign(symtable_t *st, const char *name, SymbolType expr_type);
int sem_check_var_usage(symtable_t *st, const char *name, SymbolType *out_type);
int sem_check_binary_op(SymbolType left, SymbolType right, SymbolType *out_res_type);
int sem_check_array_access(symtable_t *st, const char *name, SymbolType index_type, SymbolType *out_elem_type);


#endif // SEMANTIC_H
