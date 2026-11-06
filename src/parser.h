/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Parser_h
#define Parser_h
#include "scanner.h"
#include "ast.h"
typedef struct {
  Scanner_struct scanner;
  Token_struct token;
  int indent;
  Ast_struct *expr;
  Token_struct peek;
  int peek_indent;
  int has_peek;
  char *save;
} Parser_struct;
void parser_struct_init(Parser_struct *parser_struct);
int parser_struct_next(Parser_struct *parser_struct);
int parser_struct_ch(Parser_struct *parser_struct, Token expected);
int parser_struct_prog(Parser_struct *parser_struct);
int parser_struct_f_header(Parser_struct *parser_struct);
int parser_struct_call(Parser_struct *parser_struct);
int parser_struct_sep(Parser_struct *parser_struct);
int parser_struct_expr(Parser_struct *parser_struct);
int parser_struct_var(Parser_struct *parser_struct, int call);
int parser_struct_assign(Parser_struct *parser_struct, int call);
int parser_struct_ret(Parser_struct *parser_struct, int call);
int parser_struct_expr_stmt(Parser_struct *parser_struct);
int parser_struct_if(Parser_struct *parser_struct);
int parser_struct_while(Parser_struct *parser_struct);
int parser_struct_stmt(Parser_struct *parser_struct);
int parser_struct_block(Parser_struct *parser_struct, int indent);
int parser_struct_body(Parser_struct *parser_struct, int indent);
void parser_struct_free(Parser_struct *parser_struct);
#endif
