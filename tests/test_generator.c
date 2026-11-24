/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/error.h"
#include "../src/generator.h"
#include "../src/parser.h"
#include "../src/semantic.h"

int main(void) {
    const char *src =
        "import ifj26.*\n"
        "def add(a: Int, b: Double): Double =\n"
        "  a + b\n"
        "@main def run(): Unit =\n"
        "  var x: Int = 10\n"
        "  var y: Double = x\n"
        "  y = add(x, 2.5)\n"
        "  while x > 0 do\n"
        "    if x == 1 then\n"
        "      val z: Int = x\n"
        "      print(z)\n"
        "    else\n"
        "      print(y)\n"
        "    x = x - 1\n";

    FILE *in = fopen("build/tmp_in.ifj", "w");
    assert(in != NULL);
    fputs(src, in);
    fclose(in);

    assert(freopen("build/tmp_in.ifj", "r", stdin) != NULL);
    assert(freopen("build/tmp_out.ifjcode", "w", stdout) != NULL);

    Ast_tree tree;
    assert(parser_struct_run(&tree) == Error_ok);
    assert(sem_check_program(&tree) == Error_ok);
    assert(generate(&tree) == Error_ok);
    ast_struct_free(&tree);
    fflush(stdout);

    FILE *out = fopen("build/tmp_out.ifjcode", "r");
    assert(out != NULL);
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, out);
    buf[n] = '\0';
    fclose(out);

    remove("build/tmp_in.ifj");
    remove("build/tmp_out.ifjcode");

    assert(strstr(buf,
        "LABEL $add\n"
        "PUSHFRAME\n"
        "DEFVAR LF@a_1\n"
        "DEFVAR LF@b_2\n"
        "POPS LF@b_2\n"
        "POPS LF@a_1\n") != NULL);

    assert(strstr(buf,
        "LABEL $run\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x_3\n"
        "DEFVAR LF@y_4\n"
        "DEFVAR LF@z_5\n"
        "PUSHS int@10\n"
        "POPS LF@x_3\n") != NULL);

    assert(strstr(buf, "PUSHS LF@x_3\nINT2FLOATS\nPOPS LF@y_4\n") != NULL);
    assert(strstr(buf, "PUSHS LF@x_3\nPUSHS float@0x1.4p+1\nCREATEFRAME\nCALL $add\nPOPS LF@y_4\n") != NULL);

    fprintf(stderr, "generator tests passed\n");
    return 0;
}