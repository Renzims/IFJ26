#include "codegen.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static FILE *output_stream = NULL;
static int scope_count = 0;
static int label_count = 0;

void code_init(FILE *out) {
    if (out != NULL) {
        output_stream = out;
    }
    else {
        output_stream = stdout;
    }
}

void code_print_int(long long val) {
    fprintf(output_stream, "int@%lld", val);
}

void code_print_db(double val) {
    fprintf(output_stream, "float@%a", val);
}

void code_print_bool(bool val) {
    if (val == true) {
        fprintf(output_stream, "bool@true");
    }
    else {
        fprintf(output_stream, "bool@false");
    }
}

void code_print_str(const char *str) {
    fprintf(output_stream, "string@");
    if (str == NULL) {
        return;
    }
    int i = 0;
    while (str[i] != '\0') {
        unsigned char c = (unsigned char)str[i];

        if (c <= 32 || c == '#' || c == '\\') {
            fprintf(output_stream, "\\%03d", (int)c);
        }
        else {
            fprintf(output_stream, "%c", c);
        }
        i++;
    }
}

void code_print_nil(void) {
    fprintf(output_stream, "nil@nil");
}

void code_push_int(long long val) {
    fprintf(output_stream, "PUSHS ");
    code_print_int(val);
    fprintf(output_stream, "\n");
}

void code_push_db(double val) {
    fprintf(output_stream, "PUSHS ");
    code_print_db(val);
    fprintf(output_stream, "\n");
}

void code_push_bool(bool val) {
    fprintf(output_stream, "PUSHS ");
    code_print_bool(val);
    fprintf(output_stream, "\n");
}

void code_push_str(const char *str) {
    fprintf(output_stream, "PUSHS ");
    code_print_str(str);
    fprintf(output_stream, "\n");
}
void code_push_nil(void) {
    fprintf(output_stream, "PUSHS nil@nil\n");
}

void code_push_var(const char *frame, const char *name) {
    fprintf(output_stream, "PUSHS %s@%s\n", frame, name);
}

void code_pop_var(const char *frame, const char *name) {
    fprintf(output_stream, "POPS %s@%s\n", frame, name);
}

void code_createframe(void) {
    fprintf(output_stream, "CREATEFRAME\n");
}

void code_pushframe(void) {
    fprintf(output_stream, "PUSHFRAME\n");
}

void code_popframe(void) {
    fprintf(output_stream, "POPFRAME\n");
}

void code_defvar(const char *frame, const char *name) {
    fprintf(output_stream, "DEFVAR %s@%s\n", frame, name);
}

void code_defvar_scoped(const char *name, int scope_id) {
    fprintf(output_stream, "DEFVAR LF@%s_%d\n", name, scope_id);
}

void code_push_var_scoped(const char *name, int scope_id) {
    fprintf(output_stream, "PUSHS LF@%s_%d\n", name, scope_id);
}

void code_pop_var_scoped(const char *name, int scope_id) {
    fprintf(output_stream, "POPS LF@%s_%d\n", name, scope_id);
}

void code_call(const char *name) {
    fprintf(output_stream, "CALL $%s\n", name);
}

void code_return(void) {
    fprintf(output_stream, "POPFRAME\n");
    fprintf(output_stream, "RETURN\n");
}

void code_fbegin(const char *name) {
    fprintf(output_stream, "\nLABEL $%s\n", name);
    fprintf(output_stream, "PUSHFRAME\n");
}

void code_fend(void) {
    fprintf(output_stream, "POPFRAME\n");
    fprintf(output_stream, "RETURN\n");
}

void code_pop_tmp(void) {
    fprintf(output_stream, "POPS GF@tmp1\n");
}

int code_next_scope(void) {
    scope_count++;
    return scope_count;
}

int code_next_label(void) {
    label_count++;
    return label_count;
}

void code_label(const char *name, int id) {
    fprintf(output_stream, "LABEL $&%s_%d\n", name, id);
}

void code_jump(const char *name, int id) {
    fprintf(output_stream, "JUMP $&%s_%d\n", name, id);
}

void code_jump_ifeq(const char *name, int id) {
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "JUMPIFEQ $&%s_%d GF@tmp1 bool@true\n", name, id);
}

void code_jump_ifneq(const char *name, int id) {
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "JUMPIFNEQ $&%s_%d GF@tmp1 bool@true\n", name, id);
}

void code_short_and(int id){
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "JUMPIFNEQ $&and_false_%d GF@tmp1 bool@true\n", id);
}
void code_end_and(int id){
    fprintf(output_stream, "JUMP $&and_end_%d\n", id);
    fprintf(output_stream, "LABEL $&and_false_%d\n", id);
    fprintf(output_stream, "PUSHS bool@false\n");
    fprintf(output_stream, "LABEL $&and_end_%d\n", id);
}
void code_short_or(int id){
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "JUMPIFEQ $&or_true_%d GF@tmp1 bool@true\n", id);
}
void code_short_and(int id){
    fprintf(output_stream, "JUMP $&or_end_%d\n", id);
    fprintf(output_stream, "LABEL $&or_true_%d\n", id);
    fprintf(output_stream, "PUSHS bool@true\n");
    fprintf(output_stream, "LABEL $&or_end_%d\n", id);
}

void code_adds(void) { fprintf(output_stream, "ADDS\n"); }
void code_subs(void) { fprintf(output_stream, "SUBS\n"); }
void code_muls(void) { fprintf(output_stream, "MULS\n"); }
void code_divs(void) { fprintf(output_stream, "DIVS\n"); }
void code_idivs(void) { fprintf(output_stream, "IDIVS\n"); }
void code_negs_int(void) {
    fprintf(output_stream, "PUSHS int@-1\n");
    fprintf(output_stream, "MULS\n");
}
void code_negs_db(void) {
    fprintf(output_stream, "PUSHS float@-0x1p+0\n");
    fprintf(output_stream, "MULS\n");
}

void code_lts(void) { fprintf(output_stream, "LTS\n"); }
void code_gts(void) { fprintf(output_stream, "GTS\n"); }
void code_eqs(void) { fprintf(output_stream, "EQS\n"); }
void code_ands(void) { fprintf(output_stream, "ANDS\n"); }
void code_ors(void) { fprintf(output_stream, "ORS\n"); }
void code_nots(void) { fprintf(output_stream, "NOTS\n"); }

void code_neqs(void) {
    code_eqs();
    code_nots();
}
void code_ltes(void) {
    code_gts();
    code_nots();
}
void code_gtes(void) {
    code_lts();
    code_nots();
}

void code_int2floats_below(void) {
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "INT2FLOATS\n");
    fprintf(output_stream, "PUSHS GF@tmp1\n");
}

void code_concats(void) {
    fprintf(output_stream, "POPS GF@tmp2\n");
    fprintf(output_stream, "POPS GF@tmp1\n");
    fprintf(output_stream, "CONCAT GF@res GF@tmp1 GF@tmp2\n");
    fprintf(output_stream, "PUSHS GF@res\n");
}

void code_int2floats(void) { fprintf(output_stream, "INT2FLOATS\n"); }
void code_float2ints(void) { fprintf(output_stream, "FLOAT2INTS\n"); }

void code_binop(Ops o, Types l, Types r) {
    if(o == OP_ADD && l == TYPE_STR && r == TYPE_STR) {
        code_concats();
        return;
    }

    if (l == TYPE_INT && r == TYPE_DB) {
        code_int2floats_below();
        l = TYPE_DB;
    }
    else if (l == TYPE_DB && r == TYPE_INT) {
        code_int2floats();
        r = TYPE_DB;
    }
    switch (o) {
        case OP_ADD: code_adds(); break;
        case OP_SUB: code_subs(); break;
        case OP_MUL: code_muls(); break;
        case OP_DIV:
        if (l == TYPE_INT && r == TYPE_INT) {
            code_idivs();
        }
        else {
            code_divs();
        }
        break;
        case OP_LT: code_lts(); break;
        case OP_GT: code_gts(); break;
        case OP_LTE: code_ltes(); break;
        case OP_GTE: code_gtes(); break;
        case OP_EQ: code_eqs(); break;
        case OP_NEQ: code_neqs(); break;
        case OP_AND: code_ands(); break;
        case OP_OR: code_ors(); break;
        default: break;
    }
}

void code_unop(Ops o, Types t) {
    if (o == OP_NOT) {
        code_nots();
    }
    else if (o == OP_NEG) {
        if (t == TYPE_INT) {
            code_negs_int();
        }
        else if (t == TYPE_DB) {
            code_negs_db();
        }
    }
}

void code_built(void) {
    static const char built_code[] =
        "\n# Built-in: readLine()\n"
        "LABEL $readLine\n"
        "PUSHFRAME\n"
        "DEFVAR LF@ret\n"
        "READ LF@ret string\n"
        "JUMPIFNEQ $&readLine_ok LF@ret nil@nil\n"
        "MOVE LF@ret string@\n"
        "LABEL $&readLine_ok\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: readInt()\n"
        "LABEL $readInt\n"
        "PUSHFRAME\n"
        "DEFVAR LF@ret\n"
        "READ LF@ret int\n"
        "JUMPIFNEQ $&readInt_ok LF@ret nil@nil\n"
        "MOVE LF@ret int@0\n"
        "LABEL $&readInt_ok\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: readDouble()\n"
        "LABEL $readDouble\n"
        "PUSHFRAME\n"
        "DEFVAR LF@ret\n"
        "READ LF@ret float\n"
        "JUMPIFNEQ $&readDouble_ok LF@ret nil@nil\n"
        "MOVE LF@ret float@0x0p+0\n"
        "LABEL $&readDouble_ok\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: readBoolean()\n"
        "LABEL $readBoolean\n"
        "PUSHFRAME\n"
        "DEFVAR LF@ret\n"
        "READ LF@ret bool\n"
        "JUMPIFNEQ $&readBool_ok LF@ret nil@nil\n"
        "MOVE LF@ret bool@false\n"
        "LABEL $&readBool_ok\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: chr(i: Int)\n"
        "LABEL $chr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@i\n"
        "POPS LF@i\n"
        "DEFVAR LF@ret\n"
        "INT2CHAR LF@ret LF@i\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: ord(s: String, i: Int)\n"
        "LABEL $ord\n"
        "PUSHFRAME\n"
        "DEFVAR LF@i\n"
        "POPS LF@i\n"
        "DEFVAR LF@s\n"
        "POPS LF@s\n"
        "DEFVAR LF@ret\n"
        "DEFVAR LF@len\n"
        "STRLEN LF@len LF@s\n"
        "DEFVAR LF@cmp\n"
        "LT LF@cmp LF@i int@0\n"
        "JUMPIFEQ $&ord_fail LF@cmp bool@true\n"
        "LT LF@cmp LF@i LF@len\n"
        "JUMPIFEQ $&ord_fail LF@cmp bool@false\n"
        "STRI2INT LF@ret LF@s LF@i\n"
        "JUMP $&ord_end\n"
        "LABEL $&ord_fail\n"
        "MOVE LF@ret int@-1\n"
        "LABEL $&ord_end\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: toInt(d: Double)\n"
        "LABEL $toInt\n"
        "PUSHFRAME\n"
        "DEFVAR LF@ret\n"
        "POPS LF@ret\n"
        "FLOAT2INT LF@ret LF@ret\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: strLength(s: String)\n"
        "LABEL $strLength\n"
        "PUSHFRAME\n"
        "DEFVAR LF@s\n"
        "POPS LF@s\n"
        "DEFVAR LF@ret\n"
        "STRLEN LF@ret LF@s\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: subStr(s: String, i: Int, j: Int)\n"
        "LABEL $subStr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@j\n"
        "POPS LF@j\n"
        "DEFVAR LF@i\n"
        "POPS LF@i\n"
        "DEFVAR LF@s\n"
        "POPS LF@s\n"
        "DEFVAR LF@ret\n"
        "MOVE LF@ret string@\n"
        "DEFVAR LF@len\n"
        "STRLEN LF@len LF@s\n"
        "DEFVAR LF@cmp\n"
        "LT LF@cmp LF@i int@0\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "LT LF@cmp LF@j int@0\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "GT LF@cmp LF@i LF@j\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "GT LF@cmp LF@i LF@len\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "EQ LF@cmp LF@i LF@len\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "GT LF@cmp LF@j LF@len\n"
        "JUMPIFEQ $&sub_err LF@cmp bool@true\n"
        "DEFVAR LF@ch\n"
        "LABEL $&sub_loop\n"
        "EQ LF@cmp LF@i LF@j\n"
        "JUMPIFEQ $&sub_end LF@cmp bool@true\n"
        "GETCHAR LF@ch LF@s LF@i\n"
        "CONCAT LF@ret LF@ret LF@ch\n"
        "ADD LF@i LF@i int@1\n"
        "JUMP $&sub_loop\n"
        "LABEL $&sub_err\n"
        "EXIT int@40\n"
        "LABEL $&sub_end\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: toStr(x: Any)\n"
        "LABEL $toStr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x\n"
        "POPS LF@x\n"
        "DEFVAR LF@t\n"
        "DEFVAR LF@ret\n"
        "TYPE LF@t LF@x\n"
        "JUMPIFEQ $&tostr_s LF@t string@string\n"
        "JUMPIFEQ $&tostr_i LF@t string@int\n"
        "JUMPIFEQ $&tostr_f LF@t string@float\n"
        "JUMPIFEQ $&tostr_b LF@t string@bool\n"
        "MOVE LF@ret string@()\n"
        "JUMP $&tostr_done\n"
        "LABEL $&tostr_s\n"
        "MOVE LF@ret LF@x\n"
        "JUMP $&tostr_done\n"
        "LABEL $&tostr_i\n"
        "INT2STR LF@ret LF@x\n"
        "JUMP $&tostr_done\n"
        "LABEL $&tostr_f\n"
        "FLOAT2STR LF@ret LF@x\n"
        "JUMP $&tostr_done\n"
        "LABEL $&tostr_b\n"
        "MOVE LF@ret string@false\n"
        "JUMPIFEQ $&tostr_done LF@x bool@false\n"
        "MOVE LF@ret string@true\n"
        "LABEL $&tostr_done\n"
        "PUSHS LF@ret\n"
        "POPFRAME\n"
        "RETURN\n"

        "\n# Built-in: print(x: Any)\n"
        "LABEL $print\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x\n"
        "POPS LF@x\n"
        "DEFVAR LF@t\n"
        "TYPE LF@t LF@x\n"
        "JUMPIFEQ $&print_nil LF@t string@nil\n"
        "WRITE LF@x\n"
        "JUMP $&print_done\n"
        "LABEL $&print_nil\n"
        "WRITE string@()\n"
        "LABEL $&print_done\n"
        "PUSHS nil@nil\n"
        "POPFRAME\n"
        "RETURN\n";

    fputs(built_code, output_stream);
}

void code_start(void) {
    if (!output_stream) return;

    fprintf(output_stream, ".IFJcode26\n");
    fprintf(output_stream, "DEFVAR GF@tmp1\n");
    fprintf(output_stream, "DEFVAR GF@tmp2\n");
    fprintf(output_stream, "DEFVAR GF@res\n");
    fprintf(output_stream, "JUMP $&entry\n");
}

void code_end(const char *main) {
    if (!output_stream) return;

    fprintf(output_stream, "\nLABEL $&entry\n");
    fprintf(output_stream, "CREATEFRAME\n");
    fprintf(output_stream, "CALL $%s\n", main);
    fprintf(output_stream, "EXIT int@0\n");

    code_built();
}