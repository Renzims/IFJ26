#include "codegen.h"
#include "builtins.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static FILE *output_stream = NULL;
static int scope_count = 0;
static int label_count = 0;

static char *b_buf = NULL;
static size_t b_len = 0;
static size_t b_cap = 0;
static bool b_func = false;

static void put_char(char c) {
    if (!b_func) {
        fputc(c, output_stream);
        return;
    }
    if (b_len + 1 >= b_cap) {
       if (b_cap == 0) {
        b_cap = 1024;
       }
       else {
        b_cap = b_cap * 2;
       }
       char *tmp = (char *)realloc(b_buf, b_cap);
       if (tmp == NULL) exit(99);
       b_buf = tmp;
    }
    b_buf[b_len++] = c;
}

static void emit(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof(buf)) exit(99);
    for (int i = 0; buf[i] != '\0'; i++) {
        put_char(buf[i]);
    }
    put_char('\n');
}

void code_init(FILE *out) {
    if (out != NULL) {
        output_stream = out;
    }
    else {
        output_stream = stdout;
    }
    b_func = false;
    b_len = 0;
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
    const char *prefix = "PUSHS string@";
    for (int i = 0; prefix[i] != '\0'; i++) {
        put_char(prefix[i]);
    }
    for (; str != NULL && *str != '\0'; str++) {
        unsigned char c = (unsigned char)*str;
        if (c <= 32 || c == '#' || c == '\\') {
            char esc[5];
            snprintf(esc, sizeof(esc), "\\%03d", (int)c);
            for (int i = 0; esc[i] != '\0'; i++) {
                put_char(esc[i]);
            }
        }
        else {
            put_char((char)c);
        }
    }
    put_char('\n');
}

void code_push_var(const char *name, const int scope_id) {
    emit("PUSHS LF@%s_%d", name, scope_id);
}
void code_pop_var(const char *name, const int scope_id) {
    emit("POPS LF@%s_%d", name, scope_id);
}
void code_defvar(const char *name, const int scope_id) {
    fprintf(output_stream, "DEFVAR LF@%s_%d\n", name, scope_id);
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
    fprintf(output_stream, "\nLABEL $%s\n", name);
    fprintf(output_stream, "PUSHFRAME\n");
    b_len = 0;
    b_func = true;
}

void code_fend(void) {
    code_return();
    b_func = false;
    if (b_buf != NULL && b_len > 0) {
        fwrite(b_buf, 1, b_len, output_stream);
    }
    b_len = 0;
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

void code_jump_if_true(const char *name, int id) {
    emit("POPS GF@tmp1");
    emit("JUMPIFEQ $&%s_%d GF@tmp1 bool@true", name, id);
}

void code_jump_if_false(const char *name, int id) {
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
        case OP_LTE: emit("GTS"); emit("NOTS"); break;
        case OP_GTE: emit("LTS"); emit("NOTS"); break;
        case OP_EQ: emit("EQS"); break;
        case OP_NEQ: emit("EQS"); emit("NOTS"); break;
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
    emit(".IFJcode26");
    emit("DEFVAR GF@tmp1");
    emit("DEFVAR GF@tmp2");
    emit("DEFVAR GF@res");
    emit("JUMP $&entry");
}

void code_end(const char *main) {
    emit("\nLABEL $&entry");
    code_call(main);
    emit("EXIT int@0");

    fputs(builtins_code, output_stream);

    free(b_buf);
    b_buf = NULL;
    b_cap = 0;
}