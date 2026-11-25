/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Ast_h
#define Ast_h
#include "token.h"
#include "types.h"
typedef enum {
  Ast_prog,
  Ast_func,
  Ast_param,
  Ast_block,
  Ast_var,
  Ast_assign,
  Ast_call,
  Ast_ret,
  Ast_if,
  Ast_while,
  Ast_expr_stmt,
  Ast_id,
  Ast_num,
  Ast_dec,
  Ast_str,
  Ast_unit,
  Ast_unary,
  Ast_binary,
  Ast_bool
} Ast;
typedef struct {
  Ast kind;
  Token op;
  char *text;
  unsigned int length;
  unsigned int line;
  unsigned int column;
  int is_var;
  int is_main;
  Types type;
  int symbol_id;
  int left;
  int right;
  int body;
  int other;
  int next;
} Ast_struct;
typedef struct {
  Ast_struct *data;
  int count;
  int root;
} Ast_tree;
void ast_struct_init(Ast_tree *tree);
int ast_struct_new(Ast_tree *tree, Ast kind, Token op, char *text,
                   unsigned int length, unsigned int line,
                   unsigned int column);
void ast_struct_free(Ast_tree *tree);
#endif
