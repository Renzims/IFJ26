/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include "codegen.h"
#include "builtins.h"
#include <stdarg.h>

static FILE *output_stream = NULL;
static int label_count = 0;

//helper to print formated instruction line
static void emit(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(output_stream, fmt, ap);
    va_end(ap);
    fputc('\n', output_stream);
}

//initialize target output stream
void code_init(FILE *out) {
    if (out != NULL) {
        output_stream = out;
    }
    else {
        output_stream = stdout;
    }
}

//push literals values to the stuck
void code_push_int(long long val) {
    emit("PUSHS int@%lld", val);
}
void code_push_db(double val) {
    emit("PUSHS float@%a", val);
}
void code_push_nil(void) {
    emit("PUSHS nil@nil");
}
void code_push_bool(bool val){
    emit("PUSHS bool@%s", val ? "true" : "false");
}

//push string literal with IFJcode escape sequences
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

//local frame variable access
void code_push_var(const char *name, int scope_id) {
    emit("PUSHS LF@%s_%d", name, scope_id);
}
void code_pop_var(const char *name, int scope_id) {
    emit("POPS LF@%s_%d", name, scope_id);
}
void code_defvar(const char *name, int scope_id) {
    emit("DEFVAR LF@%s_%d", name, scope_id);
}
void code_pop_tmp(void) {
    emit("POPS GF@tmp1");
}

//function call and frame managment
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

//control flow labels and conditional jumps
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

void code_jump_if_false(const char *name, int id) {
    emit("POPS GF@tmp1");
    emit("JUMPIFNEQ $&%s_%d GF@tmp1 bool@true", name, id);
}

void code_jump_if_true(const char *name, int id) {
    emit("POPS GF@tmp1");
    emit("JUMPIFEQ $&%s_%d GF@tmp1 bool@true", name, id);
}

void code_int2floats(void) {
    emit("INT2FLOATS");
}

//stack-based binary operations and implicit int->double conversions
void code_binop(Token o, Types l, Types r) {
    if(o == Token_plus && l == Type_string && r == Type_string) {
        emit("POPS GF@tmp2");
        emit("POPS GF@tmp1");
        emit("CONCAT GF@res GF@tmp1 GF@tmp2");
        emit("PUSHS GF@res");
        return;
    }

    if (l == Type_int && r == Type_double) {
        emit("POPS GF@tmp1");
        emit("INT2FLOATS");
        emit("PUSHS GF@tmp1");
        l = Type_double;
    }
    else if (l == Type_double && r == Type_int) {
        emit("INT2FLOATS");
        r = Type_double;
    }
    switch (o) {
        case Token_plus: emit("ADDS"); break;
        case Token_minus: emit("SUBS"); break;
        case Token_star: emit("MULS"); break;
        case Token_slash:
        if (l == Type_int && r == Type_int) {
            emit("IDIVS");
        }
        else {
            emit("DIVS");
        } break;
        case Token_less: emit("LTS"); break;
        case Token_greater: emit("GTS"); break;
        case Token_less_equal: emit("GTS"); emit("NOTS"); break;
        case Token_greater_equal: emit("LTS"); emit("NOTS"); break;
        case Token_equal: emit("EQS"); break;
        case Token_not_equal: emit("EQS"); emit("NOTS"); break;
	case Token_and: emit("ANDS"); break;
	case Token_or: emit("ORS"); break;
        default: break;
    }
}

//unary plus/minus on top of stack
void code_unop(Token o, Types t) {
    if (o == Token_not){
	    emit("NOTS");
	    return;
    }
    if (o == Token_minus) {
        if (t == Type_int) {
            code_push_int(-1);
        }
        else {
            code_push_db(-1.0);
        }
        emit("MULS");
    }
}

//emit file header and global temporary variables
void code_start(void) {
    emit(".IFJcode26");
    emit("DEFVAR GF@tmp1");
    emit("DEFVAR GF@tmp2");
    emit("DEFVAR GF@res");
    emit("JUMP $&entry");
}

//emit entry point and append builtin funcs
void code_end(const char *main) {
    emit("\nLABEL $&entry");
    code_call(main);
    emit("EXIT int@0");
    fputs(builtins_code, output_stream);
}
