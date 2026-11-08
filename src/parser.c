/*
 * IFJ26 Compiler
 * Author: Ivan Honchar (xhonchi00)
 */
#include "parser.h"
#include "error.h"
#include <string.h>
void parser_struct_init(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return;
  }
  scanner_struct_init(&parser_struct->scanner);
  token_struct_init(&parser_struct->token);
  parser_struct->indent = 0;
}
int parser_struct_next(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  int er = scanner_struct_get(&parser_struct->scanner, &parser_struct->token);
  if (er != Error_ok) {
    return er;
  }
  parser_struct->indent = parser_struct->scanner.indent;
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
    return parser_struct_next(parser_struct);
  }
  if (parser_struct->token.token == Token_eof) {
    return Error_ok;
  }
  return 2;
}
int parser_struct_type(Parser_struct *parser_struct) {
  Token_struct *token = &parser_struct->token;
  if (token->token == Token_type_unit) {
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
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_rparen) {
    return parser_struct_next(parser_struct);
  }
  while (1) {
    if (parser_struct->token.token != Token_id) {
      return 2;
    }
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    er = parser_struct_ch(parser_struct, Token_colon);
    if (er != Error_ok) {
      return er;
    }
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token != Token_comma) {
      break;
    }
    int comma_line = parser_struct->token.line;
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
  return parser_struct_ch(parser_struct, Token_rparen);
}
int parser_struct_f_header(Parser_struct *parser_struct) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token == Token_main) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token == Token_newline) {
      er = parser_struct_next(parser_struct);
      if (er != Error_ok) {
        return er;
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
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_param(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_colon) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
  }
  return parser_struct_ch(parser_struct, Token_assign);
}
int parser_struct_term(Parser_struct *parser_struct) {
  Token_struct *token = &parser_struct->token;
  switch (token->token) {
  case Token_id:
  case Token_string:
    return parser_struct_next(parser_struct);
  case Token_int:
    if (token->string == 0 || strcmp(token->string, "Int") == 0) {
      return 2;
    }
    return parser_struct_next(parser_struct);
  case Token_double:
    if (token->string == 0 || strcmp(token->string, "Double") == 0) {
      return 2;
    }
    return parser_struct_next(parser_struct);
  case Token_lparen: {
    int er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    return parser_struct_ch(parser_struct, Token_rparen);
  }
  default:
    return 2;
  }
}
int parser_struct_call(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != Token_id) {
    return 2;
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
    return parser_struct_next(parser_struct);
  }
  while (1) {
    er = parser_struct_term(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    if (parser_struct->token.token != Token_comma) {
      break;
    }
    int comma_line = parser_struct->token.line;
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
  return parser_struct_ch(parser_struct, Token_rparen);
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
  if (parser_struct == 0) {
    return Error_internal;
  }
  if (parser_struct->token.token != Token_val &&
      parser_struct->token.token != Token_var) {
    return 2;
  }
  er = parser_struct_next(parser_struct);
  if (er != Error_ok) {
    return er;
  }
  er = parser_struct_ch(parser_struct, Token_id);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_colon) {
    er = parser_struct_next(parser_struct);
    if (er != Error_ok) {
      return er;
    }
    er = parser_struct_type(parser_struct);
    if (er != Error_ok) {
      return er;
    }
  }
  er = parser_struct_ch(parser_struct, Token_assign);
  if (er != Error_ok) {
    return er;
  }
  return parser_struct_value(parser_struct, call);
}
int parser_struct_assign(Parser_struct *parser_struct, int call) {
  int er;
  if (parser_struct == 0) {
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
  return parser_struct_value(parser_struct, call);
}
int parser_struct_ret(Parser_struct *parser_struct, int call) {
  int er;
  if (parser_struct == 0) {
    return Error_internal;
  }
  er = parser_struct_ch(parser_struct, Token_return);
  if (er != Error_ok) {
    return er;
  }
  if (parser_struct->token.token == Token_newline ||
      parser_struct->token.token == Token_semicolon ||
      parser_struct->token.token == Token_eof) {
    return Error_ok;
  }
  return parser_struct_value(parser_struct, call);
}
int parser_struct_expr_stmt(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return Error_internal;
  }
  return parser_struct_expr(parser_struct);
}
void parser_struct_free(Parser_struct *parser_struct) {
  if (parser_struct == 0) {
    return;
  }
  scanner_struct_free(&parser_struct->scanner);
}
