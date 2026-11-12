#ifndef SYMBOL_H
#define SYMBOL_H

#include "types.h"
#include <stdbool.h>

typedef Types SymbolType;

typedef struct {
	SymbolType type;
	bool is_mutable;
	int id;
}SymbolData;

typedef struct func_info {
	char *name;

	int param_count;
	char **param_names;	// Each name allocated to heap
	SymbolType *param_types;

	SymbolType declared_return; // Type_none if omitted
	SymbolType inferred_return; // Type_none until inferred
	bool return_known;
	bool has_declared_return;

	bool is_main;
	bool checking;	// Recursion dfs
	bool checked;

	int ast_node;	// Index of ast_func
	unsigned int line;
	unsigned int column;
}FuncInfo;

#endif


