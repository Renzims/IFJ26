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

#endif