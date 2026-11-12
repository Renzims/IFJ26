#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/symtable.h"


int main(){
	symtable_t *st = symtable_init();
	assert(st != NULL);
	assert(symtable_scope_push(st));
	int a_id = 0, dup_id = 0, shadow_id = 0;
	SymbolData v = {.type = Type_int, .is_mutable = true, .id = 0};

	assert(symtable_insert(st, "a", v, &a_id) == Sym_insert_ok);
	assert(a_id > 0);
	assert(symtable_insert(st, "a", v, &dup_id) == Sym_insert_duplicate);
	assert(dup_id == 0);

	assert(symtable_scope_push(st));
	assert(symtable_insert(st, "a", v, &shadow_id) == Sym_insert_ok);
	assert(shadow_id != a_id);

	SymbolData out;
	assert(symtable_lookup(st, "a", &out));
	assert(out.id == shadow_id);
	assert(symtable_lookup_local(st, "a", &out));
	assert(out.id == shadow_id);
	assert(symtable_depth(st) == 2);

	symtable_scope_pop(st);
	assert(symtable_scope_push(st));
	assert(!symtable_lookup_local(st, "a", &out));
	assert(symtable_lookup(st, "a", &out) && out.id == a_id);

	symtable_scope_pop(st);

	symtable_scope_push(st);
	int b_id = 0;

	assert(symtable_insert(st, "b", v, &b_id) == Sym_insert_ok);
	assert(b_id > shadow_id);
	symtable_scope_pop(st);

	FuncInfo *fn = calloc(1, sizeof(*fn));
	assert(fn != NULL);
	fn->name = strdup("f");
	fn->param_count = 1;
	fn->param_names = calloc(1, sizeof(*fn->param_names));
	fn->param_types = calloc(1, sizeof(*fn->param_types));
	assert(fn->name && fn->param_names && fn->param_types);
	fn->param_names[0] = strdup("x");
	fn->param_types[0] = Type_int;
	fn->declared_return = Type_int;
	fn->has_declared_return = true;
	assert(fn->declared_return == Type_int);
	assert(fn->has_declared_return == true);

	assert(symtable_func_insert(st, fn) == Sym_insert_ok);
	assert(symtable_func_lookup(st, "f") == fn);
	assert(strcmp(symtable_func_lookup(st, "f")->param_names[0], "x") ==  0);


	FuncInfo *dup = calloc(1, sizeof(*dup));
	assert(dup != NULL);
	dup->name = strdup("f");
	assert(symtable_func_insert(st, dup) == Sym_insert_duplicate);
	assert(symtable_func_lookup(st, "f") == fn);
	FuncInfo *got = symtable_func_lookup(st, "f");
	assert(got == fn);
	assert(got->param_count == 1);
	assert(strcmp(got->param_names[0], "x") == 0);
	assert(got->param_types[0] == Type_int);
	assert(got->declared_return == Type_int);
	assert(got->has_declared_return == true);
	symtable_func_free(dup);

	symtable_free(st);
	puts("symtable tests passed");

	// No scope check
	symtable_t *empty = symtable_init();
	assert(empty != NULL);
	assert(symtable_insert(empty, "x", v, NULL) == Sym_insert_no_scope);
	symtable_free(empty);

	return 0;

}

