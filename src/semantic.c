#include "semantic.h"
#include <stdlib.h>
#include <stdio.h>

// When parser encounters a declaration statement
int sem_check_var_decl(symtable_t *st, const char *name, SymbolType type,
                       int arr_size) {
  SymbolData existing;

  // Err4: Redefinition inside the exact same lcoal scope block level
  if (symtable_lookup_local(st, name, &existing)) {
    fprintf(stderr, "Semnatic Error: Variable '%s' redefined in this scope.\n",
            name);
    return Error_redefinition;
  }

  // Set up initial symbol details
  SymbolData new_var;
  new_var.type = type;
  new_var.is_init = false; // Declared but not initialized
  new_var.arr_size = (type == TYPE_ARRAY) ? arr_size : 0;

  symtable_insert(st, name, new_var);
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

  // Err 6: Type safety verification
  if (var_data.type != expr_type) {
    fprintf(stderr,
            "Semantic Error: Cannot assign type %d to variable '%s' of type "
            "'%d'.\n",
            expr_type, name, var_data.type);
    return Error_type;
  }

  // Success: Update the symbol state inside the scope tree
  var_data.is_init = true;
  symtable_insert(st, name, var_data);
  return Error_ok;
}

// Variable read / usage check
int sem_check_var_usage(symtable_t *st, const char *name,
                        SymbolType *out_type) {
  SymbolData var_data;

  // Err 3: Loop up var across all parent/local scope layers
  if (!symtable_lookup(st, name, &var_data)) {
    fprintf(stderr, "Semanting Error: Using undefined variable '%s'.\n", name);
    return Error_undefined;
  }

  // Err 10: Reading unintialized memory
  if (!var_data.is_init) {
    fprintf(stderr,
            "Semnatic Error: Variable '%s' is used before initialization.\n",
            name);
    return Error_semantic;
  }

  *out_type = var_data.type;
  return Error_ok;
}

// Excpressions and mathematical ops check
// Evals binary rules
int sem_check_binary_op(SymbolType left, SymbolType right,
                        SymbolType *out_res_type) {
  // Err 6: Strict typing rules
  if (left != right) {
    fprintf(
        stderr,
        "Semantic Error: Incompatible operand types in binary expression.\n");
    return Error_type;
  }

  // If ops are valid, expr yields same type
  *out_res_type = left;
  return Error_ok;
}

// Arr validation check
int sem_check_array_access(symtable_t *st, const char *name,
                           SymbolType index_type, SymbolType *out_elem_type) {
  SymbolData var_data;

  if (!symtable_lookup(st, name, &var_data))
    return Error_undefined;
  if (var_data.type != TYPE_ARRAY) {
    fprintf(stderr, "Semantic Error: Identifier '%s' is not an array.\n", name);
    return Error_type;
  }

  // Arr indices must resolve to an int type
  if (index_type != TYPE_INT) {
    fprintf(stderr, "Semantic Error: Array index must be an integer.\n");
    return Error_argument;
  }

  // Placeholder type ret
  *out_elem_type = TYPE_INT;
  return Error_ok;
}
