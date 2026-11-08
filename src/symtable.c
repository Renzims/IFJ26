#include "symtable.h"
#include <stdlib.h>

// Initialize a symtable
symtable_t *symtable_init() {
  symtable_t *st = malloc(sizeof(symtable_t));
  if (st) {
    st->top = NULL;
  }
  return st;
}

bool symtable_scope_push(symtable_t *st) {
  if (!st)
    return false;
  scope_t *new_scope = malloc(sizeof(scope_t));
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

bool symtable_insert(symtable_t *st, const char *key, SymbolData data) {
  if (!st || !st->top)
    return false;
  return bst_insert(&(st->top->root), key, data);
}

bool symtable_lookup(symtable_t *st, const char *key, SymbolData *out_data) {
  if (!st)
    return false;

  scope_t *curr = st->top;
  while (curr != NULL) {
    // search through current scope, then move out
    if (bst_search(curr->root, key, out_data)) {
      return true;
    }

    curr = curr->next;
  }
  return false; // symbol not found in any visible scope
}

bool symtable_lookup_local(symtable_t *st, const char *key,
                           SymbolData *out_data) {
  if (!st || !st->top)
    return false;
  // checks only in the current scope
  return bst_search(st->top->root, key, out_data);
}

void symtable_free(symtable_t *st) {
  if (!st)
    return;
  while (st->top != NULL) {
    symtable_scope_pop(st);
  }
  free(st);
}
