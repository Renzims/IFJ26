#include "symtable.h"
#include "bst.h"
#include <stdlib.h>
#include <string.h>

typedef struct scope {
	bst_node_t *root;
	struct scope *next;
} scope_t;

struct symtable {
	scope_t *top;
	int next_id;
	FuncInfo **funcs;
	int func_count;
	int func_cap;
};

// Initialize a symtable
symtable_t *symtable_init(void) {
  symtable_t *st = calloc(1, sizeof(symtable_t));
  if (st != NULL) {
    st->next_id = 1; // 0 is reserved for "no symbol"
  }
  return st;
}

bool symtable_scope_push(symtable_t *st) {
  if (!st)
    return false;
  scope_t *new_scope = calloc(1, sizeof(scope_t));
  if (!new_scope)
    return false;

  bst_init(&(new_scope->root));
  new_scope->next = st->top;
  st->top = new_scope;
  return true;
}

void symtable_scope_pop(symtable_t *st) {
  if (!st || !st->top)
    return;
  scope_t *tmp = st->top;
  st->top = st->top->next;

  bst_free(&(tmp->root)); // Free the bst nodes of this scope
  free(tmp);
}

int symtable_depth(const symtable_t *st){
	int depth = 0;
	for (const scope_t *tmp = (st != NULL) ? st->top : NULL;
			tmp != NULL; tmp = tmp->next){
		depth++;
	}
	return depth;
}

Sym_insert_result symtable_insert(symtable_t *st, const char *name, SymbolData data, int *out_id) {
  if (st == NULL || name == NULL)
    return Sym_insert_nomem;

  if(st->top == NULL)
	  return Sym_insert_no_scope;

  // bst_insert updates existing keys, so reject duplicates first.
  if(bst_search(st->top->root, name, NULL)){
	  return Sym_insert_duplicate;
  }
  data.id = st->next_id;
  if(!bst_insert(&st->top->root, name, data)){
	  return Sym_insert_nomem;
  }

  st->next_id++; 	// Never decrement on scope pop
  if(out_id != NULL)
	  *out_id = data.id;
  return Sym_insert_ok;

}

bool symtable_lookup(symtable_t *st, const char *name, SymbolData *out_data) {
  if (st == NULL || name == NULL)
    return false;

  for(scope_t *curr = st->top; curr != NULL; curr = curr->next){
	  if(bst_search(curr->root, name, out_data))
		  return true;
  }
  return false;
}

bool symtable_lookup_local(symtable_t *st, const char *name,
                           SymbolData *out_data) {
  if (st == NULL || st->top == NULL || name == NULL)
    return false;
  // checks only in the current scope
  return bst_search(st->top->root, name, out_data);
}

void symtable_func_free(FuncInfo *fn){
	if(fn == NULL)
		return;
	free(fn->name);
	if(fn->param_names != NULL){
		for(int i =0; i < fn->param_count; i++)
			free(fn->param_names[i]);
	}
	free(fn->param_names);
	free(fn->param_types);
	free(fn);
}


FuncInfo *symtable_func_lookup(symtable_t *st, const char *name){
	if(st == NULL || name == NULL)
		return NULL;
	for(int i = 0; i < st->func_count; i++){
		if(strcmp(st->funcs[i]->name, name) == 0)
			return st->funcs[i];
	}
	return NULL;
}

Sym_insert_result symtable_func_insert(symtable_t *st, FuncInfo *fn){
	if(st == NULL || fn == NULL || fn->name == NULL)
		return Sym_insert_nomem;
	if(symtable_func_lookup(st, fn->name) != NULL)
		return Sym_insert_duplicate;

	if(st->func_count == st->func_cap){
		int cap = (st->func_cap == 0) ? 8 : st->func_cap * 2;
		FuncInfo **tmp = realloc(st->funcs, (size_t)cap *sizeof(*tmp));
		if(tmp == NULL)
			return Sym_insert_nomem;
		st->funcs = tmp;
		st->func_cap = cap;
	}
	st->funcs[st->func_count++] = fn;
	return Sym_insert_ok;
}

void symtable_free(symtable_t *st) {
  if (st == NULL)
    return;
  while (st->top != NULL) {
    symtable_scope_pop(st);
  }
  for(int i = 0; i < st->func_count; i++)
	  symtable_func_free(st->funcs[i]);
  free(st->funcs);
  free(st);
}
