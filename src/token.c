/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "token.h"
void token_struct_init(Token_struct *token_struct) {
  if (token_struct == 0) {
    return;
  }
  token_struct->token = Token_none;
  token_struct->string = 0;
  token_struct->length = 0;
  token_struct->line = 0;
  token_struct->column = 0;
}
void token_struct_set(Token_struct *token_struct, Token token, char *string,
                      unsigned int length, unsigned int line,
                      unsigned int column) {
  if (token_struct == 0) {
    return;
  }
  token_struct->token = token;
  token_struct->string = string;
  token_struct->length = length;
  token_struct->line = line;
  token_struct->column = column;
}