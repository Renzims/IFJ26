/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#ifndef Types_h
#define Types_h
typedef enum {
  Type_none = -1,
  Type_int,
  Type_double,
  Type_string,
  Type_unit,
  Type_bool,
} Types;
#endif