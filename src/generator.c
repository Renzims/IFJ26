/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include "generator.h"
#include "codegen.h"
#include "error.h"
#include <stddef.h>

int generate(Ast_tree *tree) {
    if (tree == NULL || tree->root <= 0) {
        return Error_internal;
    }
    const char *main_name = NULL;
    for (int f = tree->data[tree->root].body; f != 0; f = tree->data[f].next) {
        if (tree->data[f].is_main && tree->data[f].text != NULL) {
            main_name = tree->data[f].text;
            break;
        }
    }
    if (main_name == NULL) {
        return Error_undefined;
    }

    code_init(stdout);
    code_start();
    code_end(main_name);
    return Error_ok;
}