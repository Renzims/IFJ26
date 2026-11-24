/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "scanner.h"
#include "error.h"
#include "token.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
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
    if (scanner_struct_same(text, "def")) {
      return Token_def;
    }
    if (scanner_struct_same(text, "do")) {
      return Token_do;
    }
    break;
  case 'D':
    if (scanner_struct_same(text, "Double")) {
      return Token_double;
    }
    break;
  case 'e':
    if (scanner_struct_same(text, "else")) {
      return Token_else;
    }
    if (scanner_struct_same(text, "extension")) {
      return Token_reserved;
    }
    break;
  case 'i':
    if (scanner_struct_same(text, "if")) {
      return Token_if;
    }
    if (scanner_struct_same(text, "import")) {
      return Token_import;
    }
    break;
  case 'I':
    if (scanner_struct_same(text, "Int"))
      return Token_int;
    break;
  case 'r':
    if (scanner_struct_same(text, "return")) {
      return Token_return;
    }
    break;
  case 'S':
    if (scanner_struct_same(text, "String")) {
      return Token_string;
    }
    break;
  case 't':
    if (scanner_struct_same(text, "true")) {
      return Token_true;
    }
    if (scanner_struct_same(text, "then")) {
      return Token_then;
    }
    if (scanner_struct_same(text, "type")) {
      return Token_reserved;
    }
    break;
  case 'U':
    if (scanner_struct_same(text, "Unit")) {
      return Token_type_unit;
    }
    break;
  case 'v':
    if (scanner_struct_same(text, "val")) {
      return Token_val;
    }
    if (scanner_struct_same(text, "var")) {
      return Token_var;
    }
    break;
  case 'w':
    if (scanner_struct_same(text, "while")) {
      return Token_while;
    }
    break;
  case 'B':
    if (scanner_struct_same(text, "Boolean")) {
      return Token_boolean;
    }
    break;
  case 'c':
    if (scanner_struct_same(text, "case")) {
      return Token_reserved;
    }
    if (scanner_struct_same(text, "class")) {
      return Token_reserved;
    }
    break;
  case 'f':
    if (scanner_struct_same(text, "false")) {
      return Token_false;
    }
    if (scanner_struct_same(text, "for")) {
      return Token_reserved;
    }
    break;
  case 'L':
    if (scanner_struct_same(text, "List")) {
      return Token_reserved;
    }
    break;
  case 'm':
    if (scanner_struct_same(text, "match")) {
      return Token_reserved;
    }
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
  scanner_struct->depth = 0;
  scanner_struct->token = 0;
  scanner_struct->indent = 0;
  scanner_struct->pending_dot = 0;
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
int symbol_check(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '_';
}
int scanner_struct_digit(int c) { return c >= '0' && c <= '9'; }
int scanner_struct_digits(Scanner_struct *scanner_struct) {
  if (!scanner_struct_digit(scanner_struct->c)) {
    return Error_lexical;
  }
  while (scanner_struct_digit(scanner_struct->c) || scanner_struct->c == '_') {
    if (scanner_struct->c == '_' &&
        (scanner_struct->length == 0 ||
         !scanner_struct_digit(
             scanner_struct->string[scanner_struct->length - 1]))) {
      return Error_lexical;
    }
    int er = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
  }
  if (scanner_struct->string[scanner_struct->length - 1] == '_') {
    return Error_lexical;
  }
  return Error_ok;
}
int scanner_struct_word(Scanner_struct *scanner_struct, Token_struct *token,
                        unsigned int line, unsigned int column) {
  scanner_struct->length = 0;
  while (symbol_check(scanner_struct->c)) {
    int er = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
  }
  if (scanner_struct->length == 1 && scanner_struct->string[0] == '_') {
    return Error_lexical;
  }
  token_struct_set(token, scanner_struct_word_type(scanner_struct->string),
                   scanner_struct->string, scanner_struct->length, line,
                   column);
  return Error_ok;
}
int scanner_struct_number(Scanner_struct *scanner_struct, Token_struct *token,
                          unsigned int line, unsigned int column) {
  int er;
  int is_double = 0;
  scanner_struct->length = 0;
  if (scanner_struct->c == '.') {
    scanner_struct_next(scanner_struct);
    if (!scanner_struct_digit(scanner_struct->c)) {
      token_struct_set(token, Token_dot, 0, 0, line, column);
      return Error_ok;
    }
    is_double = 1;
    er = scanner_struct_add(scanner_struct, '.');
    if (er != Error_ok) {
      return er;
    }
    er = scanner_struct_digits(scanner_struct);
    if (er != Error_ok) {
      return er;
    }
  } else {
    er = scanner_struct_digits(scanner_struct);
    if (er != Error_ok) {
      return er;
    }
    if (scanner_struct->string[0] == '0') {
      for (unsigned int i = 1; i < scanner_struct->length; i++) {
        if (scanner_struct->string[i] >= '1' &&
            scanner_struct->string[i] <= '9') {
          return Error_lexical;
        }
      }
    }
    if (scanner_struct->c == '.') {
      scanner_struct_next(scanner_struct);
      if (!scanner_struct_digit(scanner_struct->c)) {
        scanner_struct->pending_dot = 1;
        token_struct_set(token, Token_num, scanner_struct->string,
                         scanner_struct->length, line, column);
        return Error_ok;
      }
      is_double = 1;
      er = scanner_struct_add(scanner_struct, '.');
      if (er != Error_ok) {
        return er;
      }
      er = scanner_struct_digits(scanner_struct);
      if (er != Error_ok) {
        return er;
      }
    }
  }
  if (scanner_struct->c == 'e' || scanner_struct->c == 'E') {
    is_double = 1;
    er = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '+' || scanner_struct->c == '-') {
      er = scanner_struct_add(scanner_struct, scanner_struct->c);
      if (er != Error_ok) {
        return er;
      }
      scanner_struct_next(scanner_struct);
    }
    er = scanner_struct_digits(scanner_struct);
    if (er != Error_ok) {
      return er;
    }
  }
  if (is_double && (scanner_struct->c == 'd' || scanner_struct->c == 'D')) {
    er = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
  }
  if (symbol_check(scanner_struct->c)) {
    return Error_lexical;
  }
  if (is_double) {
    token_struct_set(token, Token_dec, scanner_struct->string,
                     scanner_struct->length, line, column);
  } else {
    token_struct_set(token, Token_num, scanner_struct->string,
                     scanner_struct->length, line, column);
  }
  return Error_ok;
}
int scanner_struct_line_comment(Scanner_struct *scanner_struct,
                                Token_struct *token, unsigned int line,
                                unsigned int column) {
  while (scanner_struct->c != '\n' && scanner_struct->c != EOF) {
    scanner_struct_next(scanner_struct);
  }
  if (scanner_struct->c == '\n') {
    scanner_struct_next(scanner_struct);
  }
  token_struct_set(token, Token_newline, 0, 0, line, column);
  return Error_ok;
}
int scanner_struct_block_comment(Scanner_struct *scanner_struct,
                                 Token_struct *token, unsigned int line,
                                 unsigned int column, int *skip) {
  int tewp = 1;
  int new_l = 0;
  scanner_struct_next(scanner_struct);
  while (tewp > 0) {
    if (scanner_struct->c == EOF) {
      return Error_lexical;
    }
    if (scanner_struct->c == '\n') {
      new_l = 1;
    }
    if (scanner_struct->c == '/') {
      scanner_struct_next(scanner_struct);
      if (scanner_struct->c == '*') {
        tewp++;
        scanner_struct_next(scanner_struct);
      }
      continue;
    }
    if (scanner_struct->c == '*') {
      scanner_struct_next(scanner_struct);
      if (scanner_struct->c == '/') {
        tewp--;
        scanner_struct_next(scanner_struct);
      }
      continue;
    }
    scanner_struct_next(scanner_struct);
  }
  if (!new_l) {
    *skip = 1;
    return Error_ok;
  }
  while (scanner_struct->c == ' ' || scanner_struct->c == '\t') {
    scanner_struct_next(scanner_struct);
  }
  if (scanner_struct->c != '\n' && scanner_struct->c != EOF) {
    return Error_lexical;
  }
  if (scanner_struct->c == '\n') {
    scanner_struct_next(scanner_struct);
  }
  token_struct_set(token, Token_newline, 0, 0, line, column);
  return Error_ok;
}
int scanner_struct_long_comment(Scanner_struct *scanner_struct,
                                Token_struct *token, unsigned int line,
                                unsigned int column, int *skip) {
  scanner_struct_next(scanner_struct);
  switch (scanner_struct->c) {
  case '/':
    return scanner_struct_line_comment(scanner_struct, token, line, column);
  case '*':
    return scanner_struct_block_comment(scanner_struct, token, line, column,
                                        skip);
  default:
    token_struct_set(token, Token_slash, 0, 0, line, column);
    return Error_ok;
  }
}
int scanner_struct_symbol(Scanner_struct *scanner_struct, Token_struct *token,
                          unsigned int line, unsigned int column) {
  switch (scanner_struct->c) {
  case '+':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_plus, 0, 0, line, column);
    return Error_ok;
  case '-':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_minus, 0, 0, line, column);
    return Error_ok;
  case '*':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_star, 0, 0, line, column);
    return Error_ok;
  case ':':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_colon, 0, 0, line, column);
    return Error_ok;
  case ',':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_comma, 0, 0, line, column);
    return Error_ok;
  case ';':
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_semicolon, 0, 0, line, column);
    return Error_ok;
  case '(':
    scanner_struct->depth++;
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_lparen, 0, 0, line, column);
    return Error_ok;
  case ')':
    if (scanner_struct->depth > 0) {
      scanner_struct->depth--;
    }
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_rparen, 0, 0, line, column);
    return Error_ok;
  case '=':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '=') {
      scanner_struct_next(scanner_struct);
      token_struct_set(token, Token_equal, 0, 0, line, column);
    } else {
      token_struct_set(token, Token_assign, 0, 0, line, column);
    }
    return Error_ok;
  case '!':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '=') {
      scanner_struct_next(scanner_struct);
      token_struct_set(token, Token_not_equal, 0, 0, line, column);
    } else {
      token_struct_set(token, Token_not, 0, 0, line, column);
    }
    return Error_ok;
  case '&':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c != '&') {
      return Error_lexical;
    }
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_and, 0, 0, line, column);
    return Error_ok;
  case '|':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c != '|') {
      return Error_lexical;
    }
    scanner_struct_next(scanner_struct);
    token_struct_set(token, Token_or, 0, 0, line, column);
    return Error_ok;
  case '<':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '=') {
      scanner_struct_next(scanner_struct);
      token_struct_set(token, Token_less_equal, 0, 0, line, column);
    } else {
      token_struct_set(token, Token_less, 0, 0, line, column);
    }
    return Error_ok;
  case '>':
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '=') {
      scanner_struct_next(scanner_struct);
      token_struct_set(token, Token_greater_equal, 0, 0, line, column);
    } else {
      token_struct_set(token, Token_greater, 0, 0, line, column);
    }
    return Error_ok;
  case '@': {
    char *main = "main";
    for (unsigned int i = 0; main[i] != 0; i++) {
      scanner_struct_next(scanner_struct);
      if (scanner_struct->c != main[i]) {
        return Error_lexical;
      }
    }
    scanner_struct_next(scanner_struct);
    if (symbol_check(scanner_struct->c)) {
      return Error_lexical;
    }
    token_struct_set(token, Token_main, 0, 0, line, column);
    return Error_ok;
  }
  default:
    return Error_lexical;
  }
}
int scanner_struct_multi_l(Scanner_struct *scanner_struct, Token_struct *token,
                           unsigned int line, unsigned int column) {
  int er;
  int temp = 0;
  scanner_struct->length = 0;
  scanner_struct_next(scanner_struct);
  while (scanner_struct->c != EOF) {
    if (scanner_struct->c == '"') {
      temp++;
      scanner_struct_next(scanner_struct);
      if (temp == 3) {
        if (scanner_struct->length == 0) {
          er = scanner_struct_add(scanner_struct, 0);
          if (er != Error_ok) {
            return er;
          }
          scanner_struct->length = 0;
        }
        token_struct_set(token, Token_str, scanner_struct->string,
                         scanner_struct->length, line, column);
        return Error_ok;
      }
      continue;
    }
    while (temp > 0) {
      er = scanner_struct_add(scanner_struct, '"');
      if (er != Error_ok) {
        return er;
      }
      temp--;
    }
    er = scanner_struct_add(scanner_struct, scanner_struct->c);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
  }
  return Error_lexical;
}
int scanner_struct_string(Scanner_struct *scanner_struct, Token_struct *token,
                          unsigned int line, unsigned int column) {
  int er;
  int temp;
  scanner_struct->length = 0;
  scanner_struct_next(scanner_struct);
  if (scanner_struct->c == '"') {
    scanner_struct_next(scanner_struct);
    if (scanner_struct->c == '"') {
      return scanner_struct_multi_l(scanner_struct, token, line, column);
    }
    er = scanner_struct_add(scanner_struct, 0);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct->length = 0;
    token_struct_set(token, Token_str, scanner_struct->string, 0, line,
                     column);
    return Error_ok;
  }
  while (scanner_struct->c != '"') {
    if (scanner_struct->c == EOF || scanner_struct->c == '\n') {
      return Error_lexical;
    }
    temp = scanner_struct->c;
    if (temp == '\\') {
      scanner_struct_next(scanner_struct);
      switch (scanner_struct->c) {
      case '\\':
        temp = '\\';
        break;
      case '"':
        temp = '"';
        break;
      case 'n':
        temp = '\n';
        break;
      case 'r':
        temp = '\r';
        break;
      case 't':
        temp = '\t';
        break;
      default:
        return Error_lexical;
      }
    }
    er = scanner_struct_add(scanner_struct, temp);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct_next(scanner_struct);
  }
  scanner_struct_next(scanner_struct);
  if (scanner_struct->length == 0) {
    er = scanner_struct_add(scanner_struct, 0);
    if (er != Error_ok) {
      return er;
    }
    scanner_struct->length = 0;
  }
  token_struct_set(token, Token_str, scanner_struct->string,
                   scanner_struct->length, line, column);
  return Error_ok;
}
int scanner_struct_get(Scanner_struct *scanner_struct, Token_struct *token) {
  unsigned int line;
  unsigned int column;
  int spaces = 0;
  int tab = 0;
  int contin = 0;
  int er;
  int skip;
  if (scanner_struct == 0 || token == 0) {
    return Error_internal;
  }
  token_struct_init(token);
  if (scanner_struct->pending_dot) {
    scanner_struct->pending_dot = 0;
    token_struct_set(token, Token_dot, 0, 0, scanner_struct->line,
                     scanner_struct->column - 1);
    return Error_ok;
  }
  while (1) {
    if (scanner_struct->column == 1) {
      spaces = 0;
      tab = 0;
      while (scanner_struct->c == ' ' || scanner_struct->c == '\t') {
        if (scanner_struct->c == ' ') {
          spaces++;
        } else {
          tab = 1;
        }
        scanner_struct_next(scanner_struct);
      }
    } else {
      while (scanner_struct->c == ' ' || scanner_struct->c == '\t') {
        scanner_struct_next(scanner_struct);
      }
    }
    line = scanner_struct->line;
    column = scanner_struct->column;
    if (scanner_struct->c == '\n') {
      scanner_struct_next(scanner_struct);
      if (scanner_struct->depth > 0) {
        contin = 1;
        continue;
      }
      if (scanner_struct->token == 0) {
        continue;
      }
      scanner_struct->token = 0;
      token_struct_set(token, Token_newline, 0, 0, line, column);
      return Error_ok;
    }
    if (scanner_struct->c == '/') {
      if (tab) {
        return Error_lexical;
      }
      skip = 0;
      er = scanner_struct_long_comment(scanner_struct, token, line, column,
                                       &skip);
      if (er != Error_ok) {
        return er;
      }
      if (skip) {
        continue;
      }
      if (token->token == Token_newline) {
        if (scanner_struct->depth > 0) {
          contin = 1;
          continue;
        }
        if (scanner_struct->token == 0) {
          continue;
        }
        scanner_struct->token = 0;
        return Error_ok;
      }
      if (contin && spaces <= scanner_struct->indent) {
        return Error_lexical;
      }
      if (scanner_struct->token == 0) {
        scanner_struct->indent = spaces;
      }
      scanner_struct->token = 1;
      return Error_ok;
    }
    if (scanner_struct->c == EOF) {
      token_struct_set(token, Token_eof, 0, 0, line, column);
      return Error_ok;
    }
    if (tab || (contin && spaces <= scanner_struct->indent)) {
      return Error_lexical;
    }
    if (scanner_struct->token == 0) {
      scanner_struct->indent = spaces;
    }
    scanner_struct->token = 1;
    if (scanner_struct->c == '"') {
      return scanner_struct_string(scanner_struct, token, line, column);
    }
    if (scanner_struct_digit(scanner_struct->c) || scanner_struct->c == '.') {
      return scanner_struct_number(scanner_struct, token, line, column);
    }
    if (symbol_check(scanner_struct->c)) {
      return scanner_struct_word(scanner_struct, token, line, column);
    }
    return scanner_struct_symbol(scanner_struct, token, line, column);
  }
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
