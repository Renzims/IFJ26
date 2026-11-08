#ifndef BST_H
#define BST_H
#include "types.h"
#include <stdbool.h>

typedef Types SymbolType;

// Struct for symbol attribs
// TODO ADT
typedef struct{
	SymbolType type;
	bool is_mutable;
}SymbolData;

// Struct for each node
typedef struct bst_node{
	char* key;
	SymbolData data;
	int height;

	struct bst_node *left;
	struct bst_node *right;
}bst_node_t;

// Init empty tree
// @param root pointer to root of the tree
void bst_init(bst_node_t **root);

// searches tree based on identifier
bool bst_search(bst_node_t *root, const char *key, SymbolData *out_data);

// Inserts a new symbol or updates a symbol in the tree
bool bst_insert(bst_node_t **root, const char *key, SymbolData data);

// Frees the tree recursively
void bst_free(bst_node_t **root);

#endif // BST_H
