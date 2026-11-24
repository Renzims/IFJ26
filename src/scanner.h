/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Scanner_h
#define Scanner_h
#include "token.h"
typedef struct {
  int c;
  unsigned int line;
  unsigned int column;
  char *string;
  unsigned int length;
  unsigned int capacity;
  int depth;
  int token;
  int indent;
  int pending_dot;
} Scanner_struct;
void scanner_struct_init(Scanner_struct *scanner_struct);
int scanner_struct_next(Scanner_struct *scanner_struct);
int scanner_struct_get(Scanner_struct *scanner_struct, Token_struct *token);
void scanner_struct_free(Scanner_struct *scanner_struct);
#endif
