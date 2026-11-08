#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

typedef enum {
    TYPE_INT,
    TYPE_DB,
    TYPE_STR,
    TYPE_BOOL,
    TYPE_NIL
} Types;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_LT,
    OP_GT,
    OP_LTE,
    OP_GTE,
    OP_EQ,
    OP_NEQ,
    OP_NEG,
    OP_NOT
} Ops;


void code_init(FILE *out);
void code_start(void);
void code_end(const char *main);

void code_fbegin(const char *name);
void code_fend(void);
void code_return(void);
void code_call(const char *name);

void code_push_int(long long val);
void code_push_db(double val);
void code_push_bool(bool val);
void code_push_str(const char *str);
void code_push_nil(void);

void code_push_var(const char *name, const int scope_id);
void code_pop_var(const char *name, const int scope_id);
void code_defvar(const char *name, const int scope_id);
void code_pop_tmp(void);

int code_next_scope(void);
int code_next_label(void);
void code_label(const char *name, int id);
void code_jump(const char *name, int id);
void code_jump_if_true(const char *name, int id);
void code_jump_if_false(const char *name, int id);

void code_short_and(int id);
void code_end_and(int id);
void code_short_or(int id);
void code_end_or(int id);


void code_binop(Ops o, Types l, Types r);
void code_unop(Ops o, Types t);
void code_int2floats(void);

#endif