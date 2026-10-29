#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

void code_init(FILE *out);

void code_generate(void);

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

#endif