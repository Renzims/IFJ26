/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Error_h
#define Error_h
typedef enum {
  Error_ok = 0,
  Error_lexical = 1,
  Error_undefined = 3,
  Error_syntax = 2,
  Error_redefinition = 4,
  Error_type = 6,
  Error_argument = 5,
  Error_immutatble = 7,
  Error_semantic = 10,
  Error_internal = 99
} Error_codes;
#endif