#include "codegen.h"

static FILE *output_stream = NULL;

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

void code_generate(void) {
    if (!output_stream) return;

    fprintf(output_stream, ".IFJcode26\n");

    fprintf(output_stream, "DEFVAR GF@tmp1\n");
    fprintf(output_stream, "DEFVAR GF@tmp2\n");
    fprintf(output_stream, "DEFVAR GF@res\n\n");
}