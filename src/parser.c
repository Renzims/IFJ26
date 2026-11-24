/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "parser.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>
int precedence_struct_parse(Parser_struct *parser_struct);
void parser_struct_init(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return;
  }
  scanner_struct_init(&parser_struct->scanner);
  token_struct_init(&parser_struct->token);
  token_struct_init(&parser_struct->peek);
  parser_struct->indent = 0;
  parser_struct->expr = 0;
  parser_struct->node = 0;
  parser_struct->root = 0;
  ast_struct_init(&parser_struct->ast);
  parser_struct->peek_indent = 0;
  parser_struct->has_peek = 0;
  parser_struct->save = 0;
}
int parser_struct_next(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  free(parser_struct->save);
  parser_struct->save = 0;
  if (parser_struct->has_peek) {
    parser_struct->token = parser_struct->peek;
    parser_struct->indent = parser_struct->peek_indent;
    parser_struct->has_peek = 0;
    return Error_ok;
  }
  int er = scanner_struct_get(&parser_struct->scanner, &parser_struct->token);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->indent = parser_struct->scanner.indent;
  return Error_ok;
}
int parser_struct_peek(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->has_peek) {
    return Error_ok;
  }
  if (parser_struct->token.string != 0) {
    unsigned int i;
    unsigned int n = parser_struct->token.length;
    parser_struct->save = malloc((size_t)n + 1);
    if (parser_struct->save == 0) {
      return Error_internal;
    }
    for (i = 0; i < n; i++) {
      parser_struct->save[i] = parser_struct->token.string[i];
    }
    parser_struct->save[n] = 0;
    parser_struct->token.string = parser_struct->save;
  }
  int er = scanner_struct_get(&parser_struct->scanner, &parser_struct->peek);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->peek_indent = parser_struct->scanner.indent;
  parser_struct->has_peek = 1;
  return Error_ok;
}
int parser_struct_ch(Parser_struct *parser_struct, Token expected) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != expected) {
    return 2;
  }
  return parser_struct_next(parser_struct);
}
int parser_struct_add(Parser_struct *parser_struct, Ast kind) {
  if (kind == Ast_prog || kind == Ast_block || kind == Ast_if ||
      kind == Ast_while || kind == Ast_ret || kind == Ast_expr_stmt ||
      kind == Ast_unit) {
    return ast_struct_new(&parser_struct->ast, kind,
                          parser_struct->token.token, 0, 0,
                          parser_struct->token.line, parser_struct->token.column);
  }
  return ast_struct_new(&parser_struct->ast, kind,
                        parser_struct->token.token, parser_struct->token.string,
                        parser_struct->token.length, parser_struct->token.line,
                        parser_struct->token.column);
}
Types parser_struct_type_value(Parser_struct *parser_struct) {
  switch (parser_struct->token.token) {
  case Token_int:
    return Type_int;
  case Token_double:
    return Type_double;
  case Token_string:
    return Type_string;
  case Token_type_unit:
    return Type_unit;
  case Token_boolean:
    return Type_bool;
  default:
    return Type_none;
  }
}
int parser_struct_type(Parser_struct *parser_struct) {
  Token_struct *token = &parser_struct->token;
  if (token->token == Token_type_unit || token->token == Token_boolean) {
    return parser_struct_next(parser_struct);
  }
  if (token->string != 0 &&
      ((token->token == Token_int && strcmp(token->string, "Int") == 0) ||
       (token->token == Token_double && strcmp(token->string, "Double") == 0) ||
       (token->token == Token_string &&
        strcmp(token->string, "String") == 0))) {
    return parser_struct_next(parser_struct);
  }
  return 2;
}
int parser_struct_param(Parser_struct *parser_struct) {
  int er = parser_struct_ch(parser_struct, Token_lparen);
  int first = 0;
  int last = 0;
  int id;
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_rparen) {
    parser_struct->node = 0;
    return parser_struct_next(parser_struct);
  }
  while (1) {
    if (parser_struct->token.token != Token_id) {
      return 2;
    }
    id = parser_struct_add(parser_struct, Ast_param);
    if (id == 0) {
      return Error_internal;
    }
    if (first == 0) {
      first = id;
    } else {
      parser_struct->ast.data[last].next = id;
    }
    last = id;
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    er = parser_struct_ch(parser_struct, Token_colon);
    if (er != Error_ok) {
      return er;
    }
    parser_struct->ast.data[id].type = parser_struct_type_value(parser_struct);
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token != Token_comma) {
      break;
    }
    unsigned int comma_line = parser_struct->token.line;
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token == Token_rparen) {
      if (parser_struct->token.line <= comma_line) {
        return 2;
      }
      break;
    }
  }
  er = parser_struct_ch(parser_struct, Token_rparen);
  if (er == Error_ok) {
    parser_struct->node = first;
  }
  return er;
}
int parser_struct_f_header(Parser_struct *parser_struct) {
  int er;
  int id;
  int main = 0;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token == Token_main) {
    main = 1;
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token == Token_newline) {
      er = parser_struct_next(parser_struct);
      if (er != Error_ok) {
        return er;
      }
      if (parser_struct->indent != 0) {
        return 2;
      }
    }
  }
  er = parser_struct_ch(parser_struct, Token_def);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token != Token_id) {
    return 2;
  }
  id = parser_struct_add(parser_struct, Ast_func);
  if (id == 0) {
    return Error_internal;
  }
  parser_struct->ast.data[id].is_main = main;
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_param(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->node;
  if (parser_struct->token.token == Token_colon) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    parser_struct->ast.data[id].type = parser_struct_type_value(parser_struct);
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
  }
  er = parser_struct_ch(parser_struct, Token_assign);
  if (er == Error_ok) {
    parser_struct->node = id;
  }
  return er;
}
int parser_struct_term(Parser_struct *parser_struct) {
  Token_struct *token = &parser_struct->token;
  int id;
  Ast kind;
  switch (token->token) {
  case Token_id:
    kind = Ast_id;
    break;
  case Token_num:
    kind = Ast_num;
    break;
  case Token_dec:
    kind = Ast_dec;
    break;
  case Token_str:
    kind = Ast_str;
    break;
  case Token_true:
  case Token_false:
    kind = Ast_bool;
    break;
  case Token_lparen: {
    int er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token != Token_rparen) {
      return 2;
    }
    id = parser_struct_add(parser_struct, Ast_unit);
    if (id == 0) {
      return Error_internal;
    }
    parser_struct->ast.data[id].op = Token_type_unit;
    parser_struct->expr = id;
    return parser_struct_next(parser_struct);
  }
  default:
    return 2;
  }
  id = parser_struct_add(parser_struct, kind);
  if (id == 0) {
    return Error_internal;
  }
  parser_struct->expr = id;
  return parser_struct_next(parser_struct);
}
int parser_struct_call(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != Token_id) {
    return 2;
  }
  int id = parser_struct_add(parser_struct, Ast_call);
  int last = 0;
  if (id == 0) {
    return Error_internal;
  }
  int er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_lparen);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_rparen) {
    er = parser_struct_next(parser_struct);
    if (er == Error_ok) {
      parser_struct->expr = id;
      parser_struct->node = id;
    }
    return er;
  }
  while (1) {
    er = parser_struct_expr(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (last == 0) {
      parser_struct->ast.data[id].left = parser_struct->expr;
    } else {
      parser_struct->ast.data[last].next = parser_struct->expr;
    }
    last = parser_struct->expr;
    parser_struct->expr = 0;
    if (parser_struct->token.token != Token_comma) {
      break;
    }
    unsigned int comma_line = parser_struct->token.line;
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token == Token_rparen) {
      if (parser_struct->token.line <= comma_line) {
        return 2;
      }
      break;
    }
  }
  er = parser_struct_ch(parser_struct, Token_rparen);
  if (er == Error_ok) {
    parser_struct->expr = id;
    parser_struct->node = id;
  }
  return er;
}
int parser_struct_sep(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token == Token_newline ||
      parser_struct->token.token == Token_semicolon) {
    return parser_struct_next(parser_struct);
  }
  if (parser_struct->token.token == Token_eof) {
    return Error_ok;
  }
  return 2;
}
int parser_struct_expr(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  return precedence_struct_parse(parser_struct);
}
int parser_struct_value(Parser_struct *parser_struct, int call) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (call) {
    return parser_struct_call(parser_struct);
  }
  return parser_struct_expr(parser_struct);
}
int parser_struct_var(Parser_struct *parser_struct, int call) {
  int er;
  int id;
  int is_var;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != Token_val &&
      parser_struct->token.token != Token_var) {
    return 2;
  }
  is_var = parser_struct->token.token == Token_var;
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token != Token_id) {
    return 2;
  }
  id = parser_struct_add(parser_struct, Ast_var);
  if (id == 0) {
    return Error_internal;
  }
  parser_struct->ast.data[id].is_var = is_var;
  er = parser_struct_ch(parser_struct, Token_id);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_colon) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    parser_struct->ast.data[id].type = parser_struct_type_value(parser_struct);
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
  }
  er = parser_struct_ch(parser_struct, Token_assign);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_value(parser_struct, call);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  parser_struct->node = id;
  return Error_ok;
}
int parser_struct_assign(Parser_struct *parser_struct, int call) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != Token_id) {
    return 2;
  }
  int id = parser_struct_add(parser_struct, Ast_assign);
  if (id == 0) {
    return Error_internal;
  }
  er = parser_struct_ch(parser_struct, Token_id);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_assign);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_value(parser_struct, call);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  parser_struct->node = id;
  return Error_ok;
}
int parser_struct_ret(Parser_struct *parser_struct, int call) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  int id = parser_struct_add(parser_struct, Ast_ret);
  if (id == 0) {
    return Error_internal;
  }
  er = parser_struct_ch(parser_struct, Token_return);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_newline ||
      parser_struct->token.token == Token_semicolon ||
      parser_struct->token.token == Token_eof) {
    parser_struct->node = id;
    return Error_ok;
  }
  er = parser_struct_value(parser_struct, call);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  parser_struct->node = id;
  return Error_ok;
}
int parser_struct_expr_stmt(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  int er = parser_struct_expr(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  // Keep the existing AST representation of a standalone function call.
  if (parser_struct->ast.data[parser_struct->expr].kind == Ast_call) {
    parser_struct->node = parser_struct->expr;
    parser_struct->expr = 0;
    return Error_ok;
  }
  int id = parser_struct_add(parser_struct, Ast_expr_stmt);
  if (id == 0) {
    return Error_internal;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  parser_struct->node = id;
  return Error_ok;
}
int parser_struct_if(Parser_struct *parser_struct) {
  int er;
  int indent = parser_struct->indent;
  int id = parser_struct_add(parser_struct, Ast_if);
  if (id == 0) {
    return Error_internal;
  }
  er = parser_struct_ch(parser_struct, Token_if);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_expr(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  er = parser_struct_ch(parser_struct, Token_then);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_newline);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_block(parser_struct, indent);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].body = parser_struct->node;
  if (parser_struct->token.token != Token_else ||
      parser_struct->indent != indent) {
    // A missing else is represented by a block containing ().
    unsigned int line = parser_struct->ast.data[id].line;
    unsigned int column = parser_struct->ast.data[id].column;
    int block = ast_struct_new(&parser_struct->ast, Ast_block, Token_none,
                               0, 0, line, column);
    int stmt = ast_struct_new(&parser_struct->ast, Ast_expr_stmt, Token_none,
                              0, 0, line, column);
    int unit = ast_struct_new(&parser_struct->ast, Ast_unit, Token_type_unit,
                              0, 0, line, column);
    if (block == 0 || stmt == 0 || unit == 0) {
      return Error_internal;
    }
    parser_struct->ast.data[block].body = stmt;
    parser_struct->ast.data[stmt].left = unit;
    parser_struct->ast.data[id].other = block;
    parser_struct->node = id;
    return Error_ok;
  }
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  // Keep the same block representation for an else-if branch.
  if (parser_struct->token.token == Token_if) {
    int block = parser_struct_add(parser_struct, Ast_block);
    if (block == 0) {
      return Error_internal;
    }
    er = parser_struct_if(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    parser_struct->ast.data[block].body = parser_struct->node;
    parser_struct->ast.data[id].other = block;
    parser_struct->node = id;
    return Error_ok;
  }
  er = parser_struct_ch(parser_struct, Token_newline);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_block(parser_struct, indent);
  if (er == Error_ok) {
    parser_struct->ast.data[id].other = parser_struct->node;
    parser_struct->node = id;
  }
  return er;
}
int parser_struct_while(Parser_struct *parser_struct) {
  int er;
  int indent = parser_struct->indent;
  int id = parser_struct_add(parser_struct, Ast_while);
  if (id == 0) {
    return Error_internal;
  }
  er = parser_struct_ch(parser_struct, Token_while);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_expr(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->ast.data[id].left = parser_struct->expr;
  parser_struct->expr = 0;
  er = parser_struct_ch(parser_struct, Token_do);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_newline);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_block(parser_struct, indent);
  if (er == Error_ok) {
    parser_struct->ast.data[id].body = parser_struct->node;
    parser_struct->node = id;
  }
  return er;
}
int parser_struct_stmt(Parser_struct *parser_struct) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  switch (parser_struct->token.token) {
  case Token_val:
  case Token_var:
    return parser_struct_var(parser_struct, 0);
  case Token_return:
    return parser_struct_ret(parser_struct, 0);
  case Token_if:
    return parser_struct_if(parser_struct);
  case Token_while:
    return parser_struct_while(parser_struct);
  case Token_id:
    er = parser_struct_peek(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->peek.token == Token_assign) {
      return parser_struct_assign(parser_struct, 0);
    }
    return parser_struct_expr_stmt(parser_struct);
  default:
    return parser_struct_expr_stmt(parser_struct);
  }
}
int parser_struct_block(Parser_struct *parser_struct, int indent) {
  int er;
  int level;
  int multi;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token == Token_eof ||
      parser_struct->indent <= indent) {
    return 2;
  }
  int id = parser_struct_add(parser_struct, Ast_block);
  int last = 0;
  if (id == 0) {
    return Error_internal;
  }
  level = parser_struct->indent;
  while (parser_struct->token.token != Token_eof &&
         parser_struct->indent == level) {
    multi = parser_struct->token.token == Token_if ||
            parser_struct->token.token == Token_while;
    er = parser_struct_stmt(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (last == 0) {
      parser_struct->ast.data[id].body = parser_struct->node;
    } else {
      parser_struct->ast.data[last].next = parser_struct->node;
    }
    last = parser_struct->node;
    if (multi) {
      continue;
    }
    if (parser_struct->token.token == Token_newline) {
      er = parser_struct_sep(parser_struct);
      if (er != Error_ok) {
        return er;
      }
      continue;
    }
    if (parser_struct->token.token == Token_semicolon) {
      er = parser_struct_sep(parser_struct);
      if (er != Error_ok) {
        return er;
      }
      if (parser_struct->token.token == Token_newline) {
        er = parser_struct_sep(parser_struct);
        if (er != Error_ok) {
          return er;
        }
        continue;
      }
      if (parser_struct->token.token == Token_eof) {
        break;
      }
      if (parser_struct->indent != level ||
          parser_struct->token.token == Token_semicolon) {
        return 2;
      }
      continue;
    }
    if (parser_struct->token.token != Token_eof) {
      return 2;
    }
  }
  if (parser_struct->token.token != Token_eof &&
      parser_struct->indent > indent) {
    return 2;
  }
  parser_struct->node = id;
  return Error_ok;
}
int parser_struct_body(Parser_struct *parser_struct, int indent) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token == Token_newline) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    return parser_struct_block(parser_struct, indent);
  }
  er = parser_struct_value(parser_struct, 0);
  if (er != Error_ok) {
    return er;
  }
  int id = parser_struct_add(parser_struct, Ast_block);
  int stmt = parser_struct_add(parser_struct, Ast_expr_stmt);
  if (id == 0 || stmt == 0) {
    return Error_internal;
  }
  parser_struct->ast.data[stmt].left = parser_struct->expr;
  parser_struct->ast.data[id].body = stmt;
  parser_struct->expr = 0;
  parser_struct->node = id;
  if (parser_struct->token.token == Token_newline) {
    return parser_struct_next(parser_struct);
  }
  if (parser_struct->token.token == Token_eof) {
    return Error_ok;
  }
  return 2;
}
int parser_struct_prog(Parser_struct *parser_struct) {
  int er = parser_struct_ch(parser_struct, Token_import);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token != Token_id ||
      parser_struct->token.string == 0 ||
      strcmp(parser_struct->token.string, "ifj26") != 0) {
    return 2;
  }
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_dot);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_star);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_newline) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
  } else if (parser_struct->token.token != Token_eof) {
    return 2;
  }
  int id = parser_struct_add(parser_struct, Ast_prog);
  int last = 0;
  if (id == 0) {
    return Error_internal;
  }
  parser_struct->root = id;
  parser_struct->ast.root = id;
  while (parser_struct->token.token != Token_eof) {
    if (parser_struct->indent != 0 ||
        (parser_struct->token.token != Token_def &&
         parser_struct->token.token != Token_main)) {
      return 2;
    }
    int indent = parser_struct->indent;
    er = parser_struct_f_header(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    int func = parser_struct->node;
    er = parser_struct_body(parser_struct, indent);
    if (er != Error_ok) {
      return er;
    }
    parser_struct->ast.data[func].body = parser_struct->node;
    if (last == 0) {
      parser_struct->ast.data[id].body = func;
    } else {
      parser_struct->ast.data[last].next = func;
    }
    last = func;
  }
  parser_struct->node = id;
  return Error_ok;
}
void parser_struct_free(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return;
  }
  free(parser_struct->save);
  ast_struct_free(&parser_struct->ast);
  scanner_struct_free(&parser_struct->scanner);
}
Ast_tree *parser_struct_get_ast(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return 0;
  }
  return &parser_struct->ast;
}
int parser_struct_run(Ast_tree *tree) {
  Parser_struct parser_struct;
  int er;
  if (tree == 0) {
    return Error_internal;
  }
  ast_struct_init(tree);
  parser_struct_init(&parser_struct);
  er = parser_struct_next(&parser_struct);
  if (er == Error_ok) {
    er = parser_struct_prog(&parser_struct);
  }
  if (er == Error_ok) {
    *tree = parser_struct.ast;
    ast_struct_init(&parser_struct.ast);
  }
  parser_struct_free(&parser_struct);
  return er;
}
