#ifndef BST_H
#define BST_H

#include <stdbool.h>

// Enums of supported variable types
typedef enum {
  TYPE_INT,
  TYPE_FLOAT,
  TYPE_BOOL,
  TYPE_STRING,
  TYPE_ARRAY,
  TYPE_NIL,
  TYPE_VOID,
  TYPE_FUNCTION,
  TYPE_UNKNOWN
} SymbolType;

// Struct for symbol attribs
typedef struct {
  SymbolType type;
  bool is_init;
  int arr_size;
} SymbolData;

// Struct for each node
typedef struct bst_node {
  char *key;       // Identifier
  SymbolData data; // what type
  int height;      // height for avl rotations

  struct bst_node *left;
  struct bst_node *right;
} bst_node_t;

// Init empty tree
// @param root pointer to root of the tree
void bst_init(bst_node_t **root);

// searches tree based on identifier
bool bst_search(bst_node_t *root, const char *key, SymbolData *out_data);

// Inserts a new symbol or updates a symbol in the tree
void bst_insert(bst_node_t **root, const char *key, SymbolData data);

// Frees the tree recursively
void bst_free(bst_node_t **root);

#endif // BST_H
