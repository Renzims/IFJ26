
/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Parser_h
#define Parser_h
#include "scanner.h"
typedef struct {
  Scanner_struct scanner;
  Token_struct token;
  int indent;
} Parser_struct;
void parser_struct_init(Parser_struct *parser_struct);
int parser_struct_next(Parser_struct *parser_struct);
int parser_struct_ch(Parser_struct *parser_struct, Token expected);
int parser_struct_prog(Parser_struct *parser_struct);
int parser_struct_f_header(Parser_struct *parser_struct);
int parser_struct_call(Parser_struct *parser_struct);
void parser_struct_free(Parser_struct *parser_struct);
#endif
