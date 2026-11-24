/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "precedence.h"
#include "ast.h"
#include "error.h"
#include <stdlib.h>
#define P_MAX 1024
enum {
  P_end,
  P_val,
  P_open,
  P_close,
  P_eq,
  P_rel,
  P_add,
  P_mul,
  P_unary,
  P_and,
  P_or,
  P_member,
  P_expr
};
typedef struct {
  int sym;
  int mark;
  Token op;
  unsigned int line;
  unsigned int column;
  int ast;
} Precedence_item;
// end, val, open, close, eq, rel, add, mul, unary, and, or, member
char precedence_table[12][12] = {
    {0,   '<', '<', 0,   '<', '<', '<', '<', '<', '<', '<', '<'},
    {'>', 0,   0,   '>', '>', '>', '>', '>', 0,   '>', '>', '>'},
    {0,   '<', '<', '=', '<', '<', '<', '<', '<', '<', '<', '<'},
    {'>', 0,   0,   '>', '>', '>', '>', '>', 0,   '>', '>', '>'},
    {'>', '<', '<', '>', 0,   0,   '<', '<', '<', '>', '>', '<'},
    {'>', '<', '<', '>', 0,   0,   '<', '<', '<', '>', '>', '<'},
    {'>', '<', '<', '>', '>', '>', '>', '<', '<', '>', '>', '<'},
    {'>', '<', '<', '>', '>', '>', '>', '>', '<', '>', '>', '<'},
    {'>', '<', '<', '>', '>', '>', '>', '>', '<', '>', '>', '<'},
    {'>', '<', '<', '>', '<', '<', '<', '<', '<', '>', '>', '<'},
    {'>', '<', '<', '>', '<', '<', '<', '<', '<', '<', '>', '<'},
    {'>', 0,   0,   '>', '>', '>', '>', '>', 0,   '>', '>', '>'}
};
int precedence_class(Token t, int want) {
  if (t == Token_dot) {
    return P_member;
  }
  if (t == Token_id || t == Token_num || t == Token_dec ||
      t == Token_str || t == Token_true || t == Token_false) {
    return P_val;
  }
  if (t == Token_lparen) {
    return P_open;
  }
  if (t == Token_rparen) {
    return P_close;
  }
  if (t == Token_not) {
    return P_unary;
  }
  if (t == Token_and) {
    return P_and;
  }
  if (t == Token_or) {
    return P_or;
  }
  if (t == Token_plus || t == Token_minus) {
    if (want == 1) {
      return P_unary;
    } else {
      return P_add;
    }
  }
  if (t == Token_star || t == Token_slash) {
    return P_mul;
  }
  if (t == Token_less || t == Token_less_equal ||
      t == Token_greater || t == Token_greater_equal) {
    return P_rel;
  }
  if (t == Token_equal || t == Token_not_equal) {
    return P_eq;
  }
  if (t == Token_newline || t == Token_semicolon || t == Token_eof ||
      t == Token_then || t == Token_do || t == Token_else ||
      t == Token_comma) {
    return P_end;
  }
  return -1;
}
int precedence_push(Precedence_item *stack, int *n, Precedence_item item) {
  if (*n >= P_MAX) {
    return Error_internal;
  }
  stack[*n] = item;
  (*n)++;
  return Error_ok;
}
int precedence_reduce(Parser_struct *parser_struct, Precedence_item *stack, int *n) {
  int start = *n - 1;
  while (start > 0 && !stack[start].mark) {
    start--;
  }
  if (start == 0) {
    return Error_syntax;
  }
  int count = *n - start;
  int ast = 0;
  if (count == 1 && stack[start].sym == P_val) {
    ast = stack[start].ast;
  } else if (count == 2 && stack[start].sym == P_expr &&
             stack[start + 1].sym == P_member) {
    ast = stack[start + 1].ast;
    parser_struct->ast.data[ast].left = stack[start].ast;
  } else if (count == 2 && stack[start].sym == P_unary &&
             stack[start + 1].sym == P_expr) {
    ast = ast_struct_new(&parser_struct->ast, Ast_unary, stack[start].op, 0, 0,
                         stack[start].line, stack[start].column);
    if (ast == 0) {
      return Error_internal;
    }
    parser_struct->ast.data[ast].right = stack[start + 1].ast;
    stack[start + 1].ast = 0;
  } else if (count == 3 && stack[start].sym == P_expr &&
             stack[start + 2].sym == P_expr &&
             (stack[start + 1].sym == P_eq ||
              stack[start + 1].sym == P_rel ||
              stack[start + 1].sym == P_add ||
              stack[start + 1].sym == P_mul ||
              stack[start + 1].sym == P_and ||
              stack[start + 1].sym == P_or)) {
    ast = ast_struct_new(&parser_struct->ast, Ast_binary, stack[start + 1].op, 0, 0,
                         stack[start + 1].line, stack[start + 1].column);
    if (ast == 0) {
      return Error_internal;
    }
    parser_struct->ast.data[ast].left = stack[start].ast;
    parser_struct->ast.data[ast].right = stack[start + 2].ast;
    stack[start].ast = 0;
    stack[start + 2].ast = 0;
  } else if (count == 3 && stack[start].sym == P_open &&
             stack[start + 1].sym == P_expr &&
             stack[start + 2].sym == P_close) {
    ast = stack[start + 1].ast;
    stack[start + 1].ast = 0;
  } else {
    return Error_syntax;
  }
  stack[start].sym = P_expr;
  stack[start].mark = 0;
  stack[start].ast = ast;
  *n = start + 1;
  return Error_ok;
}
int precedence_struct_parse(Parser_struct *parser_struct) {
  Precedence_item item;
  int n = 0;
  int er = Error_ok;
  int want = 1;
  int paren = 0;
  int b;
  int top;
  char relation;
  if (parser_struct == 0) {
    return Error_internal;
  }
  // Nested calls use separate precedence stacks.
  Precedence_item *stack = malloc(P_MAX * sizeof(Precedence_item));
  if (stack == 0) {
    return Error_internal;
  }
  item.sym = P_end;
  item.mark = 0;
  item.ast = 0;
  item.op = Token_eof;
  item.line = 0;
  item.column = 0;
  er = precedence_push(stack, &n, item);
  if (er != Error_ok) {
    free(stack);
    return er;
  }
  while (1) {
    b = precedence_class(parser_struct->token.token, want);
    if (parser_struct->token.token == Token_rparen && paren == 0) {
      b = P_end;
    }
    if (want == 1) {
      if (b == P_close && stack[n - 1].sym == P_open) {
        stack[n - 1].sym = P_val;
        stack[n - 1].ast = ast_struct_new(&parser_struct->ast, 
            Ast_unit, Token_type_unit, 0, 0,
            stack[n - 1].line, stack[n - 1].column);
        if (stack[n - 1].ast == 0) {
          er = Error_internal;
          break;
        }
        paren--;
        want = 0;
        er = parser_struct_next(parser_struct);
        if (er != Error_ok) {
          break;
        }
        continue;
      }
      if (b != P_val && b != P_open && b != P_unary) {
        er = Error_syntax;
        break;
      }
    } else {
      if (b == P_val || b == P_open || b == P_unary || b < 0) {
        er = Error_syntax;
        break;
      }
    }
    top = n - 1;
    while (top >= 0 && stack[top].sym == P_expr) {
      top--;
    }
    if (top < 0 || b < 0) {
      er = Error_syntax;
      break;
    }
    relation = precedence_table[stack[top].sym][b];
    if (relation == 0) {
      if (stack[top].sym == P_end && b == P_end && n == 2 &&
          stack[1].sym == P_expr) {
        parser_struct->expr = stack[1].ast;
        stack[1].ast = 0;
        er = Error_ok;
      } else {
        er = Error_syntax;
      }
      break;
    }
    if (relation == '>') {
      er = precedence_reduce(parser_struct, stack, &n);
      if (er != Error_ok) {
        break;
      }
      continue;
    }
    if (relation == '<' && top + 1 < n) {
      stack[top + 1].mark = 1;
    }
    item.sym = b;
    item.mark = 0;
    if (relation == '<') {
      if (top + 1 == n) {
        item.mark = 1;
      }
    }
    item.ast = 0;
    item.op = parser_struct->token.token;
    item.line = parser_struct->token.line;
    item.column = parser_struct->token.column;
    int read_call = 0;
    if (b == P_val) {
      Ast kind = Ast_id;
      if (item.op == Token_id) {
        er = parser_struct_peek(parser_struct);
        if (er != Error_ok) {
          break;
        }
        if (parser_struct->peek.token == Token_lparen) {
          er = parser_struct_call(parser_struct);
          if (er != Error_ok) {
            break;
          }
          item.ast = parser_struct->expr;
          parser_struct->expr = 0;
          read_call = 1;
        }
      } else if (item.op == Token_num) {
        kind = Ast_num;
      } else if (item.op == Token_dec) {
        kind = Ast_dec;
      } else if (item.op == Token_str) {
        kind = Ast_str;
      } else if (item.op == Token_true || item.op == Token_false) {
        kind = Ast_bool;
      }
      if (!read_call) {
        item.ast = ast_struct_new(&parser_struct->ast, kind, item.op,
                                  parser_struct->token.string,
                                  parser_struct->token.length, item.line,
                                  item.column);
      }
      if (item.ast == 0) {
        er = Error_internal;
        break;
      }
    }
    if (b == P_member) {
      er = parser_struct_next(parser_struct);
      if (er != Error_ok) {
        break;
      }
      if (parser_struct->token.token != Token_id) {
        er = Error_syntax;
        break;
      }
      item.ast = ast_struct_new(&parser_struct->ast, Ast_call, Token_dot,
                                parser_struct->token.string,
                                parser_struct->token.length, item.line,
                                item.column);
      if (item.ast == 0) {
        er = Error_internal;
        break;
      }
    }
    er = precedence_push(stack, &n, item);
    if (er != Error_ok) {
      break;
    }
    if (b == P_open) {
      paren++;
    } else if (b == P_close) {
      paren--;
    }
    if (b == P_val || b == P_close || b == P_member) {
      want = 0;
    } else {
      want = 1;
    }
    // parser_struct_call has already read past the closing parenthesis.
    if (read_call) {
      continue;
    }
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      break;
    }
  }
  free(stack);
  return er;
}
