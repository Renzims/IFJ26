/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/builtins.h"
#include "../src/codegen.h"

int main(void) {
    FILE *f = tmpfile();
    assert(f != NULL);

    code_init(f);
    code_start();
    code_fbegin("main");

    code_defvar("x", 1);
    code_push_int(42);
    code_push_db(1.5);
    code_push_nil();
    code_push_str("a b\n#\\");
    code_push_var("x", 1);
    code_pop_var("x", 1);
    code_pop_tmp();
    code_int2floats();

    code_binop(Token_plus, Type_int, Type_int);
    code_binop(Token_minus, Type_int, Type_int);
    code_binop(Token_star, Type_int, Type_int);
    code_binop(Token_slash, Type_int, Type_int);
    code_binop(Token_slash, Type_double, Type_double);

    code_binop(Token_plus, Type_int, Type_double);
    code_binop(Token_minus, Type_double, Type_int);
    code_binop(Token_plus, Type_string, Type_string);

    code_binop(Token_less, Type_int, Type_int);
    code_binop(Token_greater, Type_int, Type_int);
    code_binop(Token_less_equal, Type_int, Type_int);
    code_binop(Token_greater_equal, Type_int, Type_int);
    code_binop(Token_equal, Type_int, Type_int);
    code_binop(Token_not_equal, Type_int, Type_int);

    code_unop(Token_plus, Type_int);
    code_unop(Token_minus, Type_int);
    code_unop(Token_minus, Type_double);

    int l1 = code_next_label();
    int l2 = code_next_label();
    assert(l1 == 1 && l2 == 2);
    code_label("L", l1);
    code_jump_if_false("L", l2);
    code_jump("L", l1);

    code_call("foo");
    code_return();
    code_fend();
    code_end("main");

    rewind(f);
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);

    const char *expected =
        ".IFJcode26\n"
        "DEFVAR GF@tmp1\n"
        "DEFVAR GF@tmp2\n"
        "DEFVAR GF@res\n"
        "JUMP $&entry\n"
        "\n"
        "LABEL $main\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x_1\n"
        "PUSHS int@42\n"
        "PUSHS float@0x1.8p+0\n"
        "PUSHS nil@nil\n"
        "PUSHS string@a\\032b\\010\\035\\092\n"
        "PUSHS LF@x_1\n"
        "POPS LF@x_1\n"
        "POPS GF@tmp1\n"
        "INT2FLOATS\n"
        "ADDS\n"
        "SUBS\n"
        "MULS\n"
        "IDIVS\n"
        "DIVS\n"
        "POPS GF@tmp1\n"
        "INT2FLOATS\n"
        "PUSHS GF@tmp1\n"
        "ADDS\n"
        "INT2FLOATS\n"
        "SUBS\n"
        "POPS GF@tmp2\n"
        "POPS GF@tmp1\n"
        "CONCAT GF@res GF@tmp1 GF@tmp2\n"
        "PUSHS GF@res\n"
        "LTS\n"
        "GTS\n"
        "GTS\n"
        "NOTS\n"
        "LTS\n"
        "NOTS\n"
        "EQS\n"
        "EQS\n"
        "NOTS\n"
        "PUSHS int@-1\n"
        "MULS\n"
        "PUSHS float@-0x1p+0\n"
        "MULS\n"
        "LABEL $&L_1\n"
        "POPS GF@tmp1\n"
        "JUMPIFNEQ $&L_2 GF@tmp1 bool@true\n"
        "JUMP $&L_1\n"
        "CREATEFRAME\n"
        "CALL $foo\n"
        "POPFRAME\n"
        "RETURN\n"
        "POPFRAME\n"
        "RETURN\n"
        "\n"
        "LABEL $&entry\n"
        "CREATEFRAME\n"
        "CALL $main\n"
        "EXIT int@0\n";

    size_t exp_len = strlen(expected);
    assert(n == exp_len + strlen(builtins_code));
    assert(strncmp(buf, expected, exp_len) == 0);
    assert(strcmp(buf + exp_len, builtins_code) == 0);

    puts("codegen tests passed");
    return 0;
}
