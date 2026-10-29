#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "bst.h"
#include <stdbool.h>

// Scope node
typedef struct scope {
  bst_node_t *root;
  struct scope *next; // Pointer to outer scope
} scope_t;

// Struct for symtable
typedef struct {
  scope_t *top; // Points to current local scope
} symtable_t;

// lifecycle funcs
symtable_t *symtable_init();
void symtable_free(symtable_t *st);

// Scope management
void symtable_scope_push(symtable_t *st);
void symtable_scope_pop(symtable_t *st);

// Operations with data
void symtable_insert(symtable_t *st, const char *key, SymbolData data);
bool symtable_lookup(symtable_t *st, const char *key, SymbolData *out_data);
bool symtable_lookup_local(symtable_t *st, const char *key,
                           SymbolData *out_data);

#endif // SYMTABLE_H
