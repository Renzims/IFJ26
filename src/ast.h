/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Ast_h
#define Ast_h
#include "token.h"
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
  Ast_binary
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
  struct Ast_struct *left;
  struct Ast_struct *right;
  struct Ast_struct *body;
  struct Ast_struct *other;
  struct Ast_struct *next;
} Ast_struct;
Ast_struct *ast_struct_new(Ast kind, Token op, char *text,
                           unsigned int length, unsigned int line,
                           unsigned int column);
void ast_struct_free(Ast_struct *ast);
#endif
