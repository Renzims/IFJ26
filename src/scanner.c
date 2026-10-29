/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "scanner.h"
#include "error.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

void scanner_struct_init(Scanner_struct *scanner_struct) {
  if (scanner_struct == 0) {
    return;
  }
  scanner_struct->c = getchar();
  scanner_struct->line = 1;
  scanner_struct->column = 1;
  scanner_struct->string = 0;
  scanner_struct->length = 0;
  scanner_struct->capacity = 0;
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
int scanner_struct_get(Scanner_struct *scanner_struct, Token *token) {
  unsigned int line;
  unsigned int column;
  if (scanner_struct == 0 || token == 0) {
    return Error_internal;
  }
  token_init(token);
  while (scanner_struct->c == ' ' || scanner_struct->c == '\t') {
    scanner_struct_next(scanner_struct);
  }
  line = scanner_struct->line;
  column = scanner_struct->column;
  switch (scanner_struct->c) {
  case EOF:
    token_set(token, Token_eof, 0, 0, line, column);
    return Error_ok;
  case '\n':
    scanner_struct_next(scanner_struct);
    token_set(token, Token_newline, 0, 0, line, column);
    return Error_ok;
  default:
    break;
  }
  if (!((scanner_struct->c >= 'a' && scanner_struct->c <= 'z') ||
        (scanner_struct->c >= 'A' && scanner_struct->c <= 'Z') ||
        scanner_struct->c == '_')) {
    return Error_lexical;
  }
  scanner_struct->length = 0;
  while ((scanner_struct->c >= 'a' && scanner_struct->c <= 'z') ||
         (scanner_struct->c >= 'A' && scanner_struct->c <= 'Z') ||
         (scanner_struct->c >= '0' && scanner_struct->c <= '9') ||
         scanner_struct->c == '_') {
    int error = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (error != Error_ok) {
      return error;
    }
    scanner_struct_next(scanner_struct);
  }
  if (scanner_struct->length == 1 && scanner_struct->string[0] == '_') {
    return Error_lexical;
  }
  token_set(token, scanner_word_type(scanner_struct->string),
            scanner_struct->string, scanner_struct->length, line, column);
  return Error_ok;
}
void scanner_struct_free(Scanner_struct *scanner_struct) {
  if (scanner_struct == 0) {
    return;
  }
  free(scanner_struct->string);
  scanner_struct->string = 0;
  scanner_struct->length = 0;
  scanner_struct->capacity = 0;
}
int scanner_struct_same(char *a, char *b) {
  while (*a != 0 && *b != 0) {
    if (*a != *b) {
      return 0;
    }
    a++;
    b++;
  }
  return *a == *b;
}
Token scanner_struct_word_type(char *text) {
  switch (text[0]) {
  case 'd':
    if (scanner_struct_same(text, "def"))
      return Token_def;
    if (scanner_struct_same(text, "do"))
      return Token_do;
    break;
  case 'D':
    if (scanner_struct_same(text, "Double"))
      return Token_double;
    break;
  case 'e':
    if (scanner_struct_same(text, "else"))
      return Token_else;
    if (scanner_struct_same(text, "extension"))
      return Token_reserved;
    break;
  case 'i':
    if (scanner_struct_same(text, "if"))
      return Token_if;
    if (scanner_struct_same(text, "import"))
      return Token_import;
    break;
  case 'I':
    if (scanner_struct_same(text, "Int"))
      return Token_int;
    break;
  case 'r':
    if (scanner_struct_same(text, "return"))
      return Token_return;
    break;
  case 'S':
    if (scanner_struct_same(text, "String"))
      return Token_string;
    break;
  case 't':
    if (scanner_struct_same(text, "then"))
      return Token_then;
    if (scanner_struct_same(text, "type"))
      return Token_reserved;
    break;
  case 'U':
    if (scanner_struct_same(text, "Unit"))
      return Token_type_unit;
    break;
  case 'v':
    if (scanner_struct_same(text, "val"))
      return Token_val;
    if (scanner_struct_same(text, "var"))
      return Token_var;
    break;
  case 'w':
    if (scanner_struct_same(text, "while"))
      return Token_while;
    break;
  case 'B':
    if (scanner_struct_same(text, "Boolean"))
      return Token_reserved;
    break;
  case 'c':
    if (scanner_struct_same(text, "case"))
      return Token_reserved;
    if (scanner_struct_same(text, "class"))
      return Token_reserved;
    break;
  case 'f':
    if (scanner_struct_same(text, "for"))
      return Token_reserved;
    break;
  case 'L':
    if (scanner_struct_same(text, "List"))
      return Token_reserved;
    break;
  case 'm':
    if (scanner_struct_same(text, "match"))
      return Token_reserved;
    break;
  default:
    break;
  }
  return Token_id;
}
int scanner_struct_add(Scanner_struct *scanner, int c) {
  if (scanner->length >= UINT_MAX - 2) {
    return Error_internal;
  }
  if (scanner->length + 2 > scanner->capacity) {
    unsigned int size = scanner->capacity;
    if (size == 0) {
      size = 32;
    }
    char *text;
    while (size < scanner->length + 2) {
      if (size > UINT_MAX / 2) {
        size = scanner->length + 2;
        break;
      }
      size *= 2;
    }
    text = realloc(scanner->string, size);
    if (text == 0) {
      return Error_internal;
    }
    scanner->string = text;
    scanner->capacity = size;
  }
  scanner->string[scanner->length++] = (char)c;
  scanner->string[scanner->length] = 0;
  return Error_ok;
}