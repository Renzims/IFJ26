#define  _POSIX_C_SOURCE 200809L
#include "bst.h"
#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>


// Init the root to NULL
void bst_init(bst_node_t **root) {
  if (root != NULL)
    *root = NULL;
}

// Search for identifier in the tree
bool bst_search(bst_node_t *root, const char *key, SymbolData *out_data) {

  if (root == NULL || key == NULL) {
    return false;
  }

  // Search node
  int cmp = strcmp(key, root->key);
  if (cmp == 0) {
    if (out_data != NULL) {
      *out_data = root->data; // Copy attribs out
    }
    return true;
  }

  // If not found recursively look
  if (cmp < 0)
    return bst_search(root->left, key, out_data);
  else
    return bst_search(root->right, key, out_data);
}

// Get node height, helper function
static int get_height(bst_node_t *node) { return node ? node->height : 0; }

// Get max value, helper function
static int max(int a, int b) { return (a > b) ? a : b; }

// Recalc node height from child nodes, helper function
static void update_height(bst_node_t *node) {
  if (node)
    node->height = 1 + max(get_height(node->left), get_height(node->right));
}

// Get balance factor for avl calcs, helper function
static int get_balance(bst_node_t *node) {
  return node ? get_height(node->left) - get_height(node->right) : 0;
}

// Single rotation right, helper function
static bst_node_t *rotate_right(bst_node_t *y) {
  bst_node_t *x = y->left;
  bst_node_t *t2 = x->right;
  x->right = y;
  y->left = t2;

  update_height(y);
  update_height(x);
  return x;
}

// Single rotation left, helper function
static bst_node_t *rotate_left(bst_node_t *x) {
  bst_node_t *y = x->right;
  bst_node_t *t2 = y->left;

  y->left = x;
  x->right = t2;

  update_height(x);
  update_height(y);

  return y;
}

static bool internal_insert(bst_node_t **node, const char *key,
                                   SymbolData data) {

  // Perform standard insertion
  if (*node == NULL) {
    bst_node_t *new_node = (bst_node_t *)malloc(sizeof(bst_node_t));
    if (!new_node)
      return false; // alloc fail

    new_node->key = strdup(key);
    if(new_node->key == NULL){
	free(new_node);
	return false;
    }
    new_node->data = data;
    new_node->height = 1;
    new_node->left = NULL;
    new_node->right = NULL;
    *node = new_node;
  }

  int cmp = strcmp(key, (*node)->key);
  if (cmp < 0) {
    if(internal_insert(&(*node)->left, key, data) == false)
	    return false;
  } else if (cmp > 0) {
    if(internal_insert(&(*node)->right, key, data) == false)
	    return false;
  } else {
    // Key matches - update variable
    (*node)->data = data;
    return true;
  }

  update_height(*node);

  int balance = get_balance(*node);

  // Left Left case
  if (balance > 1 && get_balance((*node)->left) >= 0)
    *node = rotate_right(*node);

  // Right Right case
  else if (balance < -1 && get_balance((*node)->right) <= 0)
    *node = rotate_left(*node);

  // Left Right case
  else if (balance > 1 && get_balance((*node)->left) < 0) {
    (*node)->left = rotate_left((*node)->left);
    *node = rotate_right(*node);
  }

  // Right Left case
  else if (balance < -1 && get_balance((*node)->right) > 0) {
    (*node)->right = rotate_right((*node)->right);
    *node = rotate_left(*node);
  }

  return true;
}

bool bst_insert(bst_node_t **root, const char *key, SymbolData data) {
  if (root == NULL || key == NULL) {
    return false;
  }

  return internal_insert(root, key, data);

}

// Free the tree recursively
void bst_free(bst_node_t **root) {
  if (root == NULL || *root == NULL) {
    return;
  }

  bst_free(&((*root)->left));
  bst_free(&((*root)->right));

  if ((*root)->key)
    free((*root)->key);
  free(*root);
  *root = NULL;
}
