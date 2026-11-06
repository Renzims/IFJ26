/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "ast.h"
#include <stdlib.h>
Ast_struct *ast_struct_new(Ast kind, Token op, char *text,
                           unsigned int length, unsigned int line,
                           unsigned int column) {
  Ast_struct *ast = malloc(sizeof(Ast_struct));
  if (ast == 0) {
    return 0;
  }
  ast->kind = kind;
  ast->op = op;
  ast->text = 0;
  ast->length = length;
  ast->line = line;
  ast->column = column;
  ast->is_var = 0;
  ast->is_main = 0;
  ast->left = 0;
  ast->right = 0;
  ast->body = 0;
  ast->other = 0;
  ast->next = 0;
  if (text != 0) {
    ast->text = malloc((size_t)length + 1);
    if (ast->text == 0) {
      free(ast);
      return 0;
    }
    for  (int i = 0; i < length; i++) {
      ast->text[i] = text[i];
    }
    ast->text[length] = 0;
  }
  return ast;
}
void ast_struct_free(Ast_struct *ast) {
  if (ast == 0) {
    return;
  }
  ast_struct_free(ast->left);
  ast_struct_free(ast->right);
  ast_struct_free(ast->body);
  ast_struct_free(ast->other);
  ast_struct_free(ast->next);
  free(ast->text);
  free(ast);
}
