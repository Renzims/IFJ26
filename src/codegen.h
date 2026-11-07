#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

void code_init(FILE *out);

void code_start(void);
void code_end(const char *main);

void code_fbegin(const char *name);
void code_fend(void);

void code_print_int(long long val);
void code_print_db(double val);
void code_print_bool(bool val);
void code_print_str(const char *str);

void code_print_nil(void);

void code_push_int(long long val);
void code_push_db(double val);
void code_push_bool(bool val);
void code_push_str(const char *str);
void code_push_nil(void);
void code_push_var(const char *frame, const char *name);
void code_pop_var(const char *frame, const char *name);

void code_createframe(void);
void code_pushframe(void);
void code_popframe(void);
void code_defvar(const char *frame, const char *name);
void code_defvar_scoped(const char *name, int scope_id);
void code_push_var_scoped(const char *name, int scope_id);
void code_pop_var_scoped(const char *name, int scope_id);
void code_call(const char *name);
void code_return(void);
void code_pop_tmp(void);

int code_next_label(void);
void code_label(const char *name, int id);
void code_jump(const char *name, int id);
void code_jump_ifeq(const char *name, int id);
void code_jump_ifneq(const char *name, int id);

void code_adds(void);
void code_subs(void);
void code_muls(void);
void code_divs(void);
void code_idivs(void);
void code_negs_int(void);
void code_negs_db(void);
void code_concats(void);

void code_lts(void);
void code_gts(void);
void code_eqs(void);
void code_ands(void);
void code_ors(void);
void code_nots(void);
void code_ltes(void);
void code_gtes(void);
void code_neqs(void);
void code_int2floats_below(void);

void code_int2floats(void);
void code_float2ints(void);

void code_built(void);

#endif