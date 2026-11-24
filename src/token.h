/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Token_h
#define Token_h
typedef enum {
  Token_none,
  Token_eof,
  Token_newline,
  Token_indent,
  Token_dedent,
  Token_id,
  Token_int,
  Token_double,
  Token_string,
  Token_def,
  Token_do,
  Token_if,
  Token_else,
  Token_while,
  Token_return,
  Token_then,
  Token_plus,
  Token_minus,
  Token_star,
  Token_slash,
  Token_assign,
  Token_equal,
  Token_notequal,
  Token_less,
  Token_lessequal,
  Token_greater,
  Token_greaterequal,
  Token_dot,
  Token_reserved,
  Token_import,
  Token_type_unit,
  Token_val,
  Token_var,
  Token_lparen,
  Token_rparen,
  Token_colon,
  Token_comma,
  Token_semicolon,
  Token_not_equal,
  Token_less_equal,
  Token_greater_equal,
  Token_main,
  Token_num,
  Token_dec,
  Token_str,
  Token_boolean,
  Token_true,
  Token_false,
  Token_not,
  Token_and,
  Token_or
} Token;
typedef struct {
  Token token;
  char *string;
  unsigned int length;
  unsigned int line;
  unsigned int column;
} Token_struct;
void token_struct_init(Token_struct *token_struct);
void token_struct_set(Token_struct *token_struct, Token token, char *string,
                      unsigned int length, unsigned int line,
                      unsigned int column);
#endif