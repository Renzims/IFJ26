/*
 * IFJ26 Compiler
 * Author: Viktor Vasyliev (xvasylv00)
 */
#include "error.h"
#include "generator.h"
#include "parser.h"
#include "semantic.h"

int main(void) {
    Ast_tree tree;
    int e = parser_struct_run(&tree);
    if(e == Error_ok)
	    e = sem_check_program(&tree);
    if (e != Error_ok) {
        ast_struct_free(&tree);
        return e;
    }

    e = generate(&tree);
    ast_struct_free(&tree);
    return e;
}
