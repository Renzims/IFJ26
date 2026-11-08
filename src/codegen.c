#include "codegen.h"
#include "builtins.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static FILE *output_stream = NULL;
static int scope_count = 0;
static int label_count = 0;

static void emit(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(output_stream, fmt, ap);
    va_end(ap);
    fputc('\n', output_stream);
}

void code_init(FILE *out) {
    if (out != NULL) {
        output_stream = out;
    }
    else {
        output_stream = stdout;
    }
}

void code_push_int(long long val) {
    emit("PUSHS int@%lld", val);
}
void code_push_db(double val) {
    emit("PUSHS float@%a", val);
}
void code_push_bool(bool val) {
    if (val) {
        emit("PUSHS bool@true");
    }
    else {
        emit("PUSHS bool@false");
    }
}
void code_push_nil(void) {
    emit("PUSHS nil@nil");
}

void code_push_str(const char *str) {
    fputs("PUSHS string@", output_stream);
    for (; str != NULL && *str != '\0'; str++) {
        unsigned char c = (unsigned char)*str;
        if (c <= 32 || c == '#' || c == '\\') {
            fprintf(output_stream, "\\%03d", (int)c);
        }
        else {
            fputc(c, output_stream);
        }
    }
    fputc('\n', output_stream);
}

void code_push_var(const char *name, const int *scope_id) {
    emit("PUSHS LF@%s_%d", name, scope_id);
}
void code_pop_var(const char *name, const int *scope_id) {
    emit("POPS LF@%s_%d", name, scope_id);
}
void code_defvar(const char *name, const int *scope_id) {
    emit("DEFVAR LF@%s_%d", name, scope_id);
}
void code_pop_tmp(void) {
    emit("POPS GF@tmp1");
}

void code_call(const char *name) {
    emit("CREATEFRAME");
    emit("CALL $%s", name);
}

void code_return(void) {
    emit("POPFRAME");
    emit("RETURN");
}

void code_fbegin(const char *name) {
    emit("\nLABEL $%s", name);
    emit("PUSHFRAME");
}

void code_fend(void) {
    code_return();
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
    emit("LABEL $&%s_%d", name, id);
}
void code_jump(const char *name, int id) {
    emit("JUMP $&%s_%d", name, id);
}

void code_jump_ifeq(const char *name, int id) {
    emit("POPS GF@tmp1");
    emit("JUMPIFEQ $&%s_%d GF@tmp1 bool@true", name, id);
}

void code_jump_ifneq(const char *name, int id) {
    emit("POPS GF@tmp1");
    emit("JUMPIFNEQ $&%s_%d GF@tmp1 bool@true", name, id);
}

void code_short_and(int id){
    emit("POPS GF@tmp1");
    emit("JUMPIFNEQ $&and_false_%d GF@tmp1 bool@true", id);
}
void code_end_and(int id){
    emit("JUMP $&and_end_%d", id);
    emit("LABEL $&and_false_%d", id);
    emit("PUSHS bool@false");
    emit("LABEL $&and_end_%d", id);
}
void code_short_or(int id){
    emit("POPS GF@tmp1");
    emit("JUMPIFEQ $&or_true_%d GF@tmp1 bool@true", id);
}
void code_end_or(int id){
    emit("JUMP $&or_end_%d", id);
    emit("LABEL $&or_true_%d", id);
    emit("PUSHS bool@true");
    emit("LABEL $&or_end_%d", id);
}

void code_int2floats(void) { emit("INT2FLOATS"); }

void code_binop(Ops o, Types l, Types r) {
    if(o == OP_ADD && l == TYPE_STR && r == TYPE_STR) {
        emit("POPS GF@tmp2");
        emit("POPS GF@tmp1");
        emit("CONCAT GF@res GF@tmp1 GF@tmp2");
        emit("PUSHS GF@res");
        return;
    }

    if (l == TYPE_INT && r == TYPE_DB) {
        emit("POPS GF@tmp1");
        emit("INT2FLOATS");
        emit("PUSHS GF@tmp1");
        l = TYPE_DB;
    }
    else if (l == TYPE_DB && r == TYPE_INT) {
        emit("INT2FLOATS");
        r = TYPE_DB;
    }
    switch (o) {
        case OP_ADD: emit("ADDS"); break;
        case OP_SUB: emit("SUBS"); break;
        case OP_MUL: emit("MULS"); break;
        case OP_DIV:
        if (l == TYPE_INT && r == TYPE_INT) {
            emit("IDIVS");
        }
        else {
            emit("DIVS");
        } break;
        case OP_LT: emit("LTS"); break;
        case OP_GT: emit("GTS"); break;
        case OP_LTE: emit("GTS"); emit("NOTS") break;
        case OP_GTE: emit("LTS"); emit("NOTS") break;
        case OP_EQ: emit("EQS"); break;
        case OP_NEQ: emit("EQS"); emit("NOTS") break;
        default: break;
    }
}

void code_unop(Ops o, Types t) {
    if (o == OP_NOT) {
        emit("NOTS");
    }
    else if (o == OP_NEG) {
        if (t == TYPE_INT) {
            emit("PUSHS int@-1");
        }
        else {
            emit("PUSHS float@-0x1p+0");
        }
        emit("MULS");
    }
}


void code_start(void) {
    if (!output_stream) return;

    emit(".IFJcode26");
    emit("DEFVAR GF@tmp1");
    emit("DEFVAR GF@tmp2");
    emit("DEFVAR GF@res");
    emit("JUMP $&entry");
}

void code_end(const char *main) {
    if (!output_stream) return;

    emit("\nLABEL $&entry");
    code_call(main);
    emit("EXIT int@0");

    fputs(builtins_code, output_stream);
}