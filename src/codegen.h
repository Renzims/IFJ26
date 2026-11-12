/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>
#include "token.h"
#include "types.h"


void code_init(FILE *out);
void code_start(void);
void code_end(const char *main);

void code_fbegin(const char *name);
void code_fend(void);
void code_return(void);
void code_call(const char *name);

void code_push_int(long long val);
void code_push_db(double val);
void code_push_str(const char *str);
void code_push_nil(void);

void code_push_var(const char *name, int scope_id);
void code_pop_var(const char *name, int scope_id);
void code_defvar(const char *name, int scope_id);
void code_pop_tmp(void);

int code_next_label(void);
void code_label(const char *name, int id);
void code_jump(const char *name, int id);
void code_jump_if_false(const char *name, int id);

void code_binop(Token o, Types l, Types r);
void code_unop(Token o, Types t);
void code_int2floats(void);

#endif