#include "../src/parser.h"
#include "../src/error.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
const char *test_source;
int test_position;
int test_getchar(void) {
  if (test_source[test_position] == 0) return EOF;
  return (unsigned char)test_source[test_position++];
}
#define getchar test_getchar
#include "../src/scanner.c"
#undef getchar
void test_input(const char *input) {
  test_source = input;
  test_position = 0;
}
void test_scanner(void) {
  Token expected[] = {
    Token_val, Token_id, Token_colon, Token_int, Token_assign, Token_num,
    Token_newline, Token_var, Token_id, Token_colon, Token_double,
    Token_assign, Token_dec, Token_newline, Token_main, Token_str,
    Token_newline, Token_str, Token_newline, Token_eof
  };
  test_input("val x: Int = 1_000\n"
             "  var y: Double = 2.5e-2 // comment\n"
             "  @main \"hi\\n\" /* outer /* inner */ end */\n"
             "  \"\"\"a\nb\"\"\"\n");
  Scanner_struct scanner;
  Token_struct token;
  scanner_struct_init(&scanner);
  int count = sizeof(expected) / sizeof(expected[0]);
  for (int i = 0; i < count; i++) {
    assert(scanner_struct_get(&scanner, &token) == Error_ok);
    assert(token.token == expected[i]);
    if (i == 1) assert(strcmp(token.string, "x") == 0);
    if (i == 7) assert(scanner.indent == 2);
    if (i == 15) assert(strcmp(token.string, "hi\n") == 0);
    if (i == 17) assert(strcmp(token.string, "a\nb") == 0);
  }
  scanner_struct_free(&scanner);
}
void test_lex_error(const char *input) {
  Scanner_struct scanner;
  Token_struct token;
  test_input(input);
  scanner_struct_init(&scanner);
  int err;
  do {
    err = scanner_struct_get(&scanner, &token);
  } while (err == Error_ok && token.token != Token_eof);
  assert(err == Error_lexical);
  scanner_struct_free(&scanner);
}
void test_expressions(void) {
  Token expected[] = {Token_plus, Token_star, Token_minus, Token_minus};
  test_input("1 + 2 * 3\n"
             "(1 + 2) * 3\n"
             "-(1 + 2)\n"
             "10 - 3 - 2\n");
  Parser_struct parser;
  parser_struct_init(&parser);
  assert(parser_struct_next(&parser) == Error_ok);
  for (int i = 0; i < 4; i++) {
    assert(parser_struct_expr(&parser) == Error_ok);
    int node = parser.expr;
    assert(node > 0);
    assert(parser.ast.data[node].op == expected[i]);
    if (i == 0) assert(parser.ast.data[parser.ast.data[node].right].op == Token_star);
    if (i == 1) assert(parser.ast.data[parser.ast.data[node].left].op == Token_plus);
    if (i == 2) assert(parser.ast.data[node].kind == Ast_unary);
    if (i == 3) assert(parser.ast.data[parser.ast.data[node].left].op == Token_minus);
    assert(parser.token.token == Token_newline);
    assert(parser_struct_next(&parser) == Error_ok);
  }
  assert(parser.token.token == Token_eof);
  parser_struct_free(&parser);
}
void test_expr_error(const char *input) {
  Parser_struct parser;
  test_input(input);
  parser_struct_init(&parser);
  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_syntax);
  parser_struct_free(&parser);
}
void test_program(void) {
  test_input("import ifj26.*\n"
             "@main def run(): Unit =\n"
             "  var x: Int = 1 + 2 * 3\n"
             "  x = x - 1\n"
             "  print(x)\n"
             "  if x == 0 then\n"
             "    print(\"yes\")\n"
             "  else\n"
             "    print(\"no\")\n"
             "  while x > 0 do\n"
             "    x = x - 1\n"
             "  return\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
  assert(tree.root > 0);
  assert(tree.data[tree.root].kind == Ast_prog);
  int func = tree.data[tree.root].body;
  assert(tree.data[func].kind == Ast_func && tree.data[func].is_main == 1);
  int block = tree.data[func].body;
  assert(tree.data[block].kind == Ast_block);
  int node = tree.data[block].body;
  assert(tree.data[node].kind == Ast_var && tree.data[node].type == Type_int);
  node = tree.data[node].next;
  assert(tree.data[node].kind == Ast_assign);
  node = tree.data[node].next;
  assert(tree.data[node].kind == Ast_expr_stmt);
  assert(tree.data[tree.data[node].left].kind == Ast_call);
  node = tree.data[node].next;
  assert(tree.data[node].kind == Ast_if && tree.data[node].body > 0 && tree.data[node].other > 0);
  node = tree.data[node].next;
  assert(tree.data[node].kind == Ast_while && tree.data[node].body > 0);
  node = tree.data[node].next;
  assert(tree.data[node].kind == Ast_ret);
  ast_struct_free(&tree);
}
void test_functions(void) {
  test_input("import ifj26.*\n"
             "def add(a: Int, b: Int): Int = a + b\n"
             "@main def run(): Unit =\n"
             "  val x: Int = 12\n"
             "  val y: Double = 3.5\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
  int func = tree.data[tree.root].body;
  assert(strcmp(tree.data[func].text, "add") == 0);
  assert(tree.data[func].type == Type_int);
  int param = tree.data[func].left;
  assert(tree.data[param].kind == Ast_param && tree.data[param].type == Type_int);
  assert(tree.data[param].next > 0);
  int main_func = tree.data[func].next;
  assert(tree.data[main_func].is_main == 1);
  int block = tree.data[main_func].body;
  int var = tree.data[tree.data[block].body].next;
  assert(tree.data[var].type == Type_double);
  assert(tree.data[tree.data[var].left].kind == Ast_dec);
  ast_struct_free(&tree);
}
void test_program_error(const char *input) {
  Ast_tree tree;
  test_input(input);
  assert(parser_struct_run(&tree) == Error_syntax);
  ast_struct_free(&tree);
}
int main(void) {
  test_scanner();
  test_lex_error("12_\n");
  test_lex_error("\"not closed\n");
  printf("Scanner: PASS\n");
  test_expressions();
  test_expr_error("1 + * 2\n");
  test_expr_error("(1 + 2\n");
  printf("Precedence: PASS\n");
  test_program();
  test_functions();
  test_program_error("import wrong.*\n@main def run(): Unit =\n  return\n");
  test_program_error("import ifj26.*\n@main def run(): Unit =\nreturn\n");
  test_program_error("import ifj26.*\n@main def run(): Unit =\n  if 1 < 2 then\n    return\n");
  printf("Parser + AST: PASS\n");
  return 0;
}
