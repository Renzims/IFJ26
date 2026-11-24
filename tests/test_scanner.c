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
  assert(tree.data[node].kind == Ast_call);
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
void test_funexp(void) {
  test_input("foo(1 + 2, bar(3), 4) * 5\n"
             "2 * foo(3 + 4)\n"
             "foo() + 2\n"
             "foo(())\n"
             "foo(\n"
             "  1 + 2,\n"
             "  bar(3),\n"
             "  )\n");
  Parser_struct parser;
  parser_struct_init(&parser);
  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  int root = parser.expr;
  assert(parser.ast.data[root].kind == Ast_binary);
  assert(parser.ast.data[root].op == Token_star);
  assert(strcmp(parser.ast.data[parser.ast.data[root].right].text, "5") == 0);
  int call = parser.ast.data[root].left;
  assert(parser.ast.data[call].kind == Ast_call);
  assert(strcmp(parser.ast.data[call].text, "foo") == 0);
  int arg = parser.ast.data[call].left;
  assert(parser.ast.data[arg].kind == Ast_binary);
  assert(parser.ast.data[arg].op == Token_plus);
  assert(strcmp(parser.ast.data[parser.ast.data[arg].left].text, "1") == 0);
  assert(strcmp(parser.ast.data[parser.ast.data[arg].right].text, "2") == 0);
  arg = parser.ast.data[arg].next;
  assert(parser.ast.data[arg].kind == Ast_call);
  assert(strcmp(parser.ast.data[arg].text, "bar") == 0);
  assert(strcmp(parser.ast.data[parser.ast.data[arg].left].text, "3") == 0);
  arg = parser.ast.data[arg].next;
  assert(parser.ast.data[arg].kind == Ast_num);
  assert(strcmp(parser.ast.data[arg].text, "4") == 0);
  assert(parser.ast.data[arg].next == 0);
  assert(parser.token.token == Token_newline);

  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  root = parser.expr;
  assert(parser.ast.data[root].op == Token_star);
  call = parser.ast.data[root].right;
  assert(parser.ast.data[call].kind == Ast_call);
  assert(parser.ast.data[parser.ast.data[call].left].op == Token_plus);
  assert(parser.token.token == Token_newline);

  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  root = parser.expr;
  assert(parser.ast.data[root].op == Token_plus);
  call = parser.ast.data[root].left;
  assert(parser.ast.data[call].kind == Ast_call);
  assert(parser.ast.data[call].left == 0);
  assert(parser.token.token == Token_newline);

  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  call = parser.expr;
  assert(parser.ast.data[call].kind == Ast_call);
  assert(parser.ast.data[parser.ast.data[call].left].kind == Ast_unit);
  assert(parser.token.token == Token_newline);

  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  call = parser.expr;
  arg = parser.ast.data[call].left;
  assert(parser.ast.data[arg].op == Token_plus);
  arg = parser.ast.data[arg].next;
  assert(parser.ast.data[arg].kind == Ast_call);
  assert(parser.ast.data[arg].next == 0);
  assert(parser.token.token == Token_newline);
  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser.token.token == Token_eof);
  parser_struct_free(&parser);
}
void test_funexp_program(void) {
  test_input("import ifj26.*\n"
             "def f(a: Int): Int = a\n"
             "def g(): Int = f(2) + f(3)\n"
             "def h(): Int =\n"
             "  return f(1 + f(2))\n"
             "@main def run(): Unit =\n"
             "  var x = 2 * f(3 + 4)\n"
             "  x = f(1) + 2\n"
             "  print(toStr(f(x)))\n"
             "  f(1) + 2\n"
             "  if f(1) == 1 then\n"
             "    print(f(2))\n"
             "  else\n"
             "    print(f(3))\n"
             "  while f(x) > 0 do\n"
             "    x = x - 1\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
  int func = tree.data[tree.root].body;
  func = tree.data[func].next;
  int stmt = tree.data[tree.data[func].body].body;
  assert(tree.data[tree.data[stmt].left].op == Token_plus);
  func = tree.data[func].next;
  stmt = tree.data[tree.data[func].body].body;
  assert(tree.data[stmt].kind == Ast_ret);
  assert(tree.data[tree.data[stmt].left].kind == Ast_call);
  func = tree.data[func].next;
  stmt = tree.data[tree.data[func].body].body;
  assert(tree.data[stmt].kind == Ast_var);
  assert(tree.data[tree.data[stmt].left].op == Token_star);
  stmt = tree.data[stmt].next;
  assert(tree.data[stmt].kind == Ast_assign);
  assert(tree.data[tree.data[stmt].left].op == Token_plus);
  stmt = tree.data[stmt].next;
  assert(tree.data[stmt].kind == Ast_call);
  assert(strcmp(tree.data[stmt].text, "print") == 0);
  int arg = tree.data[stmt].left;
  assert(strcmp(tree.data[arg].text, "toStr") == 0);
  arg = tree.data[arg].left;
  assert(strcmp(tree.data[arg].text, "f") == 0);
  assert(strcmp(tree.data[tree.data[arg].left].text, "x") == 0);
  stmt = tree.data[stmt].next;
  assert(tree.data[stmt].kind == Ast_expr_stmt);
  assert(tree.data[tree.data[stmt].left].op == Token_plus);
  stmt = tree.data[stmt].next;
  assert(tree.data[stmt].kind == Ast_if);
  assert(tree.data[tree.data[stmt].left].op == Token_equal);
  stmt = tree.data[stmt].next;
  assert(tree.data[stmt].kind == Ast_while);
  assert(tree.data[tree.data[stmt].left].op == Token_greater);
  ast_struct_free(&tree);
}
void test_boolthen_scanner(void) {
  Token expected[] = {
      Token_boolean, Token_true, Token_false, Token_not, Token_not_equal,
      Token_and, Token_or, Token_id, Token_id, Token_id, Token_newline,
      Token_eof};
  test_input("Boolean true false ! != && || trueValue falseValue readBoolean\n");
  Scanner_struct scanner;
  Token_struct token;
  scanner_struct_init(&scanner);
  int count = sizeof(expected) / sizeof(expected[0]);
  for (int i = 0; i < count; i++) {
    assert(scanner_struct_get(&scanner, &token) == Error_ok);
    assert(token.token == expected[i]);
  }
  scanner_struct_free(&scanner);
}
void test_boolthen_expr(void) {
  test_input("true || false && !true\n"
             "!(!false)\n"
             "x > 0 && x < 10\n"
             "true && false && true\n"
             "(true || false) && true\n"
             "true == false || readBoolean()\n"
             "foo(true, !false)\n");
  Parser_struct parser;
  parser_struct_init(&parser);
  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser_struct_expr(&parser) == Error_ok);
  Ast_struct *data = parser.ast.data;
  int root = parser.expr;
  assert(data[root].op == Token_or);
  assert(data[data[root].left].kind == Ast_bool);
  assert(data[data[root].left].op == Token_true);
  assert(strcmp(data[data[root].left].text, "true") == 0);
  int right = data[root].right;
  assert(data[right].op == Token_and);
  assert(data[data[right].left].op == Token_false);
  assert(data[data[right].right].kind == Ast_unary);
  assert(data[data[right].right].op == Token_not);
  assert(data[data[data[right].right].right].op == Token_true);
  Token expected[] = {Token_not, Token_and, Token_and, Token_and,
                      Token_or, Token_id};
  int count = sizeof(expected) / sizeof(expected[0]);
  for (int i = 0; i < count; i++) {
    assert(parser.token.token == Token_newline);
    assert(parser_struct_next(&parser) == Error_ok);
    assert(parser_struct_expr(&parser) == Error_ok);
    data = parser.ast.data;
    root = parser.expr;
    assert(data[root].op == expected[i]);
    if (i == 0) assert(data[data[root].right].op == Token_not);
    if (i == 1) {
      assert(data[data[root].left].op == Token_greater);
      assert(data[data[root].right].op == Token_less);
    }
    if (i == 2) assert(data[data[root].left].op == Token_and);
    if (i == 3) assert(data[data[root].left].op == Token_or);
    if (i == 4) {
      assert(data[data[root].left].op == Token_equal);
      assert(data[data[root].right].kind == Ast_call);
    }
    if (i == 5) {
      assert(data[root].kind == Ast_call);
      assert(data[data[root].left].kind == Ast_bool);
      assert(data[data[data[root].left].next].op == Token_not);
    }
  }
  assert(parser.token.token == Token_newline);
  assert(parser_struct_next(&parser) == Error_ok);
  assert(parser.token.token == Token_eof);
  parser_struct_free(&parser);
}
void test_boolthen_program(void) {
  test_input("import ifj26.*\n"
             "def check(x: Boolean): Boolean = !x\n"
             "@main def run(): Unit =\n"
             "  var active: Boolean = true\n"
             "  if active then\n"
             "    if false then\n"
             "      print(false)\n"
             "  else if check(active) then\n"
             "    print(true)\n"
             "  else if false then\n"
             "    print(false)\n"
             "  else\n"
             "    print(())\n"
             "  if active then\n"
             "    active = false\n"
             "  while !active do\n"
             "    active = readBoolean()\n"
             "  return\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
  Ast_struct *data = tree.data;
  int func = data[tree.root].body;
  assert(data[func].type == Type_bool);
  assert(data[data[func].left].type == Type_bool);
  func = data[func].next;
  int stmt = data[data[func].body].body;
  assert(data[stmt].type == Type_bool);
  assert(data[data[stmt].left].kind == Ast_bool);
  stmt = data[stmt].next;
  assert(data[stmt].kind == Ast_if);
  int inner = data[data[stmt].body].body;
  assert(data[inner].kind == Ast_if);
  int unit = data[data[data[inner].other].body].left;
  assert(data[unit].kind == Ast_unit);
  int branch = data[data[stmt].other].body;
  assert(data[branch].kind == Ast_if);
  assert(data[data[branch].left].kind == Ast_call);
  branch = data[data[branch].other].body;
  assert(data[branch].kind == Ast_if);
  assert(data[data[data[branch].other].body].kind == Ast_call);
  stmt = data[stmt].next;
  assert(data[stmt].kind == Ast_if);
  assert(data[data[stmt].other].kind == Ast_block);
  assert(data[data[data[data[stmt].other].body].left].kind == Ast_unit);
  stmt = data[stmt].next;
  assert(data[stmt].kind == Ast_while);
  assert(data[data[stmt].left].op == Token_not);
  stmt = data[stmt].next;
  assert(data[stmt].kind == Ast_ret);
  assert(data[stmt].next == 0);
  ast_struct_free(&tree);
}
void test_valmem_scanner(void) {
  Token expected[] = {
    Token_num, Token_dot, Token_id, Token_newline,
    Token_dec, Token_dot, Token_id, Token_newline,
    Token_dec, Token_dot, Token_id, Token_newline,
    Token_dec, Token_dot, Token_id, Token_newline,
    Token_dec, Token_newline, Token_eof
  };
  test_input("42.toString\n"
             "3.14.toInt\n"
             ".5.floor\n"
             "1e3.toString\n"
             "1.25\n");
  Scanner_struct scanner;
  Token_struct token;
  scanner_struct_init(&scanner);
  int count = sizeof(expected) / sizeof(expected[0]);
  for (int i = 0; i < count; i++) {
    assert(scanner_struct_get(&scanner, &token) == Error_ok);
    assert(token.token == expected[i]);
    if (i == 0) assert(strcmp(token.string, "42") == 0);
    if (i == 1) assert(token.line == 1 && token.column == 3);
    if (i == 2) assert(strcmp(token.string, "toString") == 0);
    if (i == 5) assert(token.line == 2 && token.column == 5);
  }
  scanner_struct_free(&scanner);
}
void test_valmem(void) {
  test_input("number.floor.toInt\n"
             "(1 + 2).toString\n"
             "readDouble().floor\n"
             "-3.14.floor\n"
             "(-3.14).floor\n"
             "true.toString\n"
             "().toString\n"
             "1 + text.length\n");
  Parser_struct parser;
  parser_struct_init(&parser);
  assert(parser_struct_next(&parser) == Error_ok);
  for (int i = 0; i < 8; i++) {
    assert(parser_struct_expr(&parser) == Error_ok);
    Ast_struct *data = parser.ast.data;
    int id = parser.expr;
    if (i == 3) {
      assert(data[id].kind == Ast_unary && data[id].op == Token_minus);
      id = data[id].right;
    } else if (i == 7) {
      assert(data[id].kind == Ast_binary && data[id].op == Token_plus);
      id = data[id].right;
    }
    assert(data[id].kind == Ast_call && data[id].op == Token_dot);
    int left = data[id].left;
    if (i == 0) {
      assert(strcmp(data[id].text, "toInt") == 0);
      assert(data[left].kind == Ast_call && data[left].op == Token_dot);
      assert(strcmp(data[left].text, "floor") == 0);
      left = data[left].left;
      assert(data[left].kind == Ast_id);
      assert(strcmp(data[left].text, "number") == 0);
    }
    if (i == 1) assert(data[left].kind == Ast_binary);
    if (i == 2) assert(data[left].kind == Ast_call && data[left].op == Token_id);
    if (i == 3) assert(data[left].kind == Ast_dec);
    if (i == 4) assert(data[left].kind == Ast_unary);
    if (i == 5) assert(data[left].kind == Ast_bool);
    if (i == 6) assert(data[left].kind == Ast_unit);
    if (i == 7) assert(data[left].kind == Ast_id);
    assert(parser.token.token == Token_newline);
    assert(parser_struct_next(&parser) == Error_ok);
  }
  assert(parser.token.token == Token_eof);
  parser_struct_free(&parser);
}
void test_valmem_program(void) {
  test_input("import ifj26.*\n"
             "@main def run(): Unit =\n"
             "  val n = 42.toString\n"
             "  var x = \"abc\".length\n"
             "  x = x + 1\n"
             "  if n.length > 0 && true then\n"
             "    print(readDouble().floor.toInt)\n"
             "  return\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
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
  printf("Parser + AST: PASS\n");
  test_funexp();
  test_funexp_program();
  test_expr_error("foo(1,)\n");
  test_expr_error("foo(,1)\n");
  test_expr_error("foo(1 + )\n");
  test_expr_error("foo(1 2)\n");
  test_expr_error("foo((1, 2))\n");
  test_expr_error("foo(1\n");
  test_expr_error("foo(1) 2\n");
  test_expr_error("foo()(1)\n");
  printf("FUNEXP: PASS\n");
  test_boolthen_scanner();
  test_lex_error("true & false\n");
  test_lex_error("true | false\n");
  test_boolthen_expr();
  test_expr_error("true &&\n");
  test_expr_error("true ! false\n");
  test_expr_error("|| true\n");
  test_expr_error("!\n");
  test_expr_error("1 < 2 < 3\n");
  test_expr_error("true == false == true\n");
  test_boolthen_program();
  test_input("import ifj26.*\n@main def run(): Unit =\n"
             "  if 1 < 2 then\n    return\n");
  Ast_tree tree;
  assert(parser_struct_run(&tree) == Error_ok);
  ast_struct_free(&tree);
  test_program_error("import ifj26.*\n@main def run(): Unit =\n"
                     "  if true then\n    return\n   else\n    return\n");
  test_program_error("import ifj26.*\n@main def run(): Unit =\n"
                     "  if true then return\n");
  printf("BOOLTHEN: PASS\n");
  test_valmem_scanner();
  test_valmem();
  test_valmem_program();
  test_expr_error("value.\n");
  test_expr_error(".length\n");
  test_expr_error("value..length\n");
  test_expr_error("value.length()\n");
  test_expr_error("value.length(1)\n");
  test_expr_error("value.123\n");
  printf("VALMEM: PASS\n");
  return 0;
}
