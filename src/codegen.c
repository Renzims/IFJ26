#include "codegen.h"

static FILE *output_stream = NULL;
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

void code_adds(void) { fprintf(output_stream, "ADDS\n"); }
void code_subs(void) { fprintf(output_stream, "SUBS\n"); }
void code_muls(void) { fprintf(output_stream, "MULS\n"); }
void code_divs(void) { fprintf(output_stream, "DIVS\n"); }
void code_idivs(void) { fprintf(output_stream, "IDIVS\n"); }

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

void code_int2floats(void) { fprintf(output_stream, "INT2FLOATS\n"); }
void code_float2ints(void) { fprintf(output_stream, "FLOAT2INTS\n"); }

void code_built(void) {
    fprintf(output_stream, "\n# Built-in: readLine()\n");
    fprintf(output_stream, "LABEL $readLine\n");
    fprintf(output_stream, "PUSHFRAME\n");
    fprintf(output_stream, "DEFVAR LF@ret\n");
    fprintf(output_stream, "READ LF@ret string\n");
    fprintf(output_stream, "JUMPIFNEQ $readLine_ok LF@ret nil@nil\n");
    fprintf(output_stream, "MOVE LF@ret string@\n");
    fprintf(output_stream, "LABEL $readLine_ok\n");
    fprintf(output_stream, "PUSHS LF@ret\n");
    fprintf(output_stream, "POPFRAME\n");
    fprintf(output_stream, "RETURN\n");

    fprintf(output_stream, "\n# Built-in: readInt()\n");
    fprintf(output_stream, "LABEL $readInt\n");
    fprintf(output_stream, "PUSHFRAME\n");
    fprintf(output_stream, "DEFVAR LF@ret\n");
    fprintf(output_stream, "READ LF@ret int\n");
    fprintf(output_stream, "JUMPIFNEQ $readInt_ok LF@ret nil@nil\n");
    fprintf(output_stream, "MOVE LF@ret int@0\n");
    fprintf(output_stream, "LABEL $readInt_ok\n");
    fprintf(output_stream, "PUSHS LF@ret\n");
    fprintf(output_stream, "POPFRAME\n");
    fprintf(output_stream, "RETURN\n");

    fprintf(output_stream, "\n# Built-in: readDouble()\n");
    fprintf(output_stream, "LABEL $readDouble\n");
    fprintf(output_stream, "PUSHFRAME\n");
    fprintf(output_stream, "DEFVAR LF@ret\n");
    fprintf(output_stream, "READ LF@ret float\n");
    fprintf(output_stream, "JUMPIFNEQ $readDouble_ok LF@ret nil@nil\n");
    fprintf(output_stream, "MOVE LF@ret float@0x0p+0\n");
    fprintf(output_stream, "LABEL $readDouble_ok\n");
    fprintf(output_stream, "PUSHS LF@ret\n");
    fprintf(output_stream, "POPFRAME\n");
    fprintf(output_stream, "RETURN\n");
}

void code_start(const char *main) {
    if (!output_stream) return;

    fprintf(output_stream, ".IFJcode26\n");
    fprintf(output_stream, "DEFVAR GF@tmp1\n");
    fprintf(output_stream, "DEFVAR GF@tmp2\n");
    fprintf(output_stream, "DEFVAR GF@res\n\n");

    fprintf(output_stream, "CREATEFRAME\n");
    fprintf(output_stream, "CALL $%s\n", main);

    fprintf(output_stream, "EXIT int@0\n");
}

void code_end(void) {
    if (!output_stream) return;
    code_built();
}