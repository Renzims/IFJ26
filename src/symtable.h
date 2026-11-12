#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "symbol.h"
#include <stdbool.h>

typedef struct symtable symtable_t;

typedef enum {
	Sym_insert_ok = 0,
	Sym_insert_duplicate,
	Sym_insert_nomem,
	Sym_insert_no_scope
}Sym_insert_result;

symtable_t *symtable_init(void);
void symtable_free(symtable_t *st);
void symtable_func_free(FuncInfo *fn);


// Scope management
bool symtable_scope_push(symtable_t *st);
void symtable_scope_pop(symtable_t *st);
int symtable_depth(const symtable_t *st);

// Operations with data
Sym_insert_result symtable_insert(symtable_t *st, const char *key, SymbolData data, int *out_id);
bool symtable_lookup(symtable_t *st, const char *key, SymbolData *out_data);
bool symtable_lookup_local(symtable_t *st, const char *key,
                           SymbolData *out_data);


Sym_insert_result symtable_func_insert(symtable_t *st, FuncInfo *fn);
FuncInfo *symtable_func_lookup(symtable_t *st, const char *name);
#endif // SYMTABLE_H
