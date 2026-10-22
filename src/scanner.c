/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "scanner.h"
#include <stdio.h>
void scanner_struct_init(Scanner_struct *scanner_struct) {
  if (scanner_struct == 0) {
    return;
  }
  scanner_struct->c = getchar();
  scanner_struct->line = 1;
  scanner_struct->column = 1;
}
int scanner_struct_next(Scanner_struct *scanner_struct) {
  if (scanner_struct == 0 || scanner_struct->c == EOF) {
    return EOF;
  }
  if (scanner_struct->c == '\n') {
    scanner_struct->line++;
    scanner_struct->column = 1;
  } else {
    scanner_struct->column++;
  }
  scanner_struct->c = getchar();
  return scanner_struct->c;
}