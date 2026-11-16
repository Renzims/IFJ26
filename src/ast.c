/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "ast.h"
#include <stdlib.h>
void ast_struct_init(Ast_tree *tree) {
  if (tree == 0) {
    return;
  }
  tree->data = 0;
  tree->count = 0;
  tree->root = 0;
}
int ast_struct_new(Ast_tree *tree, Ast kind, Token op, char *text,
                   unsigned int length, unsigned int line,
                   unsigned int column) {
  if (tree == 0) {
    return 0;
  }
  Ast_struct *data = realloc(tree->data,
                             (size_t)(tree->count + 2) * sizeof(Ast_struct));
  if (data == 0) {
    return 0;
  }
  tree->data = data;
  int id = tree->count + 1;
  Ast_struct *ast = &tree->data[id];
  ast->kind = kind;
  ast->op = op;
  ast->text = 0;
  ast->length = length;
  ast->line = line;
  ast->column = column;
  ast->is_var = 0;
  ast->is_main = 0;
  ast->type = Type_none;
  ast->symbol_id = 0;
  ast->left = 0;
  ast->right = 0;
  ast->body = 0;
  ast->other = 0;
  ast->next = 0;
  if (text != 0) {
    ast->text = malloc((size_t)length + 1);
    if (ast->text == 0) {
      return 0;
    }
    for (unsigned int i = 0; i < length; i++) {
      ast->text[i] = text[i];
    }
    ast->text[length] = 0;
  }
  tree->count = id;
  return id;
}
void ast_struct_free(Ast_tree *tree) {
  if (tree == 0) {
    return;
  }
  for (int i = 1; i <= tree->count; i++) {
    free(tree->data[i].text);
  }
  free(tree->data);
  ast_struct_init(tree);
}
