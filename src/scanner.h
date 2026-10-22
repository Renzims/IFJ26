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
} Scanner_struct;
void scanner_struct_init(Scanner_struct *scanner_struct);
int scanner_struct_next(Scanner_struct *scanner_struct);
#endif
