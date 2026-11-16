#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../src/symtable.h"
#include "../src/semantic.h"

// Simple helper to print test results
void print_test_result(const char *test_name, int result, int expected) {
    if (result == expected) {
        printf("[ PASS ] %s (Got: %d, Expected: %d)\n", test_name, result, expected);
    } else {
        printf("[ FAIL ] %s (Got: %d, Expected: %d)\n", test_name, result, expected);
    }
}

int main() {
    printf("=== Starting IFJ Project Module Tests ===\n\n");

    struct { BinaryOp op; SymbolType l, r; int err; SymbolType out; } cases[] = {
        {BinOp_add,  Type_int,    Type_int,    Error_ok, Type_int},
	{BinOp_add,  Type_int,    Type_double, Error_ok, Type_double},
	{BinOp_add,  Type_double, Type_int,    Error_ok, Type_double},
	{BinOp_add,  Type_string, Type_string, Error_ok, Type_string},
	{BinOp_add,  Type_string, Type_int,    Error_type, Type_none},
	{BinOp_sub,  Type_string, Type_string, Error_type, Type_none},
	{BinOp_div,  Type_int,    Type_int,    Error_ok, Type_int},
	{BinOp_div,  Type_double, Type_int,    Error_ok, Type_double},
	{BinOp_lt,   Type_int,    Type_double, Error_ok, Type_bool},
	{BinOp_lt,   Type_string, Type_string, Error_ok, Type_bool},
	{BinOp_lt,   Type_string, Type_int,    Error_type, Type_none},
	{BinOp_eq,   Type_int,    Type_double, Error_ok, Type_bool},
	{BinOp_eq,   Type_string, Type_string, Error_ok, Type_bool},
	{BinOp_eq,   Type_bool,   Type_bool,   Error_type, Type_none},
	{BinOp_eq,   Type_unit,   Type_unit,   Error_ok, Type_bool},
	{BinOp_add,  Type_none,   Type_int,    Error_type, Type_none},
    };
    // Initialize the symbol table
    symtable_t *st = symtable_init();
    if (!st) {
        fprintf(stderr, "Failed to initialize symbol table.\n");
        return Error_internal;
    }

    // Enter global scope (Scope Level 0)
    symtable_scope_push(st);
    int result;
    SymbolType current_type;

    printf("--- Test Case 1: Standard Variables ---\n");
    // 1. Declare an integer variable 'a'
    result = sem_check_var_decl(st, "a", true, Type_int, true, Type_int, NULL);
    print_test_result("Test declaration 'a'", result, Error_ok);
    assert(result == Error_ok);

    // 3. Initialize 'a' with an integer expression value
    result = sem_check_var_assign(st, "a", Type_int, NULL);
    print_test_result("Test assign 'a' to Type_int", result, Error_ok);
    assert(result == Error_ok);

    // 5. Try to assign a string to an integer variable (Type Mismatch)
    result = sem_check_var_assign(st, "a", Type_string, NULL);
    print_test_result("Test Type mismatch on 'a'", result, Error_type);
    assert(result == Error_type);

    printf("\n--- Test Case 2: Scoping and Redefinitions ---\n");
    // 1. Try to redefine 'a' in the same global scope
    result = sem_check_var_decl(st, "a",true, Type_double, true, Type_double, NULL);
    print_test_result("Test redefinition 'a'", result, Error_redefinition);
    assert(result == Error_redefinition);

    // 2. Enter a new local block (e.g., inside an 'if' or 'while' body)
    symtable_scope_push(st);
    printf("[ INFO ] Pushed a new local scope level.\n");

    // 3. Shadowing: Declare 'a' as a float in the inner scope
    result = sem_check_var_decl(st, "a", true, Type_double, true, Type_double, NULL);
    print_test_result("Test shadowing 'a' as Type_float", result, Error_ok);
    assert(result == Error_ok);

    // 4. Exit local block, destroying inner symbols
    symtable_scope_pop(st);
    printf("[ INFO ] Popped local scope level.\n");

    // 5. Verify the global 'counter' is still an integer and initialized
    result = sem_check_var_usage(st, "a", &current_type, NULL);
    assert(current_type == Type_int && "Global definition should remain Type_int");

    // Declare 'b', inference
    result = sem_check_var_decl(st, "v", false, Type_int, false, Type_none, NULL);
    print_test_result("Test inference declaration 'v'", result, Error_ok);
    assert(result == Error_ok);

    SymbolType t = Type_int;
    result = sem_check_var_usage(st, "v", &t, NULL);
    print_test_result("Test usage 'v'", result, Error_ok);
    assert(result == Error_ok);

    result = sem_check_var_assign(st, "v", Type_int, NULL);
    print_test_result("Test immutable assign 'v'", result, Error_immutable);
    assert(result == Error_immutable);

    result = sem_check_var_decl(st, "d", false, Type_int, true, Type_double, NULL);
    print_test_result("Test declaration 'd'", result, Error_ok);
    assert(result == Error_ok);

    result = sem_check_var_decl(st, "bad", false, Type_double, true, Type_int, NULL);
    print_test_result("Test declaration 'bad'", result, Error_type);
    assert(result == Error_type);

    result = sem_check_var_decl(st, "b", false, Type_bool, false, Type_none, NULL);
    print_test_result("Test declaration not infereable 'b'", result, Error_type);
    assert(result == Error_type);

    printf("\n--- Test Case 3: Missing Symbols & Expressions ---\n");
    // 1. Try using a variable that was never declared
    result = sem_check_var_usage(st, "missing_var", &current_type, NULL);
    print_test_result("Test usage 'missing_var'", result, Error_undefined);
    assert(result == Error_undefined);

    // 2. Verify expression binary operations (+, -, etc.)
    result = sem_check_binary_op(BinOp_add, Type_int, Type_int, &current_type);
    print_test_result("Test BinOp", result, Error_ok);
    assert(result == Error_ok);

    assert(current_type == Type_int && "Current type should be Type_int");

    result = sem_check_binary_op(BinOp_add, Type_int, Type_string, &current_type);
    print_test_result("Test BinOp fail", result, Error_type);
    assert(result == Error_type);

    for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++){
	    result = sem_check_binary_op(cases[i].op, cases[i].l, cases[i].r, &current_type);
	    assert(result == cases[i].err && "Result doesn't eq expected err");
	    if(result == Error_ok){
		    assert(current_type == cases[i].out && "Type doesn't match with expected type");
	    }
    }

    result = sem_check_binary_op(BinOp_add, Type_int, Type_int, NULL);
    assert(result == Error_internal && "Should be internal error");

    result = sem_check_unary_op(UnaOp_plus, Type_int, &current_type);
    assert(result == Error_ok && "Should be Error_ok");
    assert(current_type == Type_int && "Should be int");

    result = sem_check_unary_op(UnaOp_plus, Type_double, &current_type);
    assert(result == Error_ok && "Should be Error_ok");
    assert(current_type == Type_double && "Should be double");

    result = sem_check_unary_op(UnaOp_plus, Type_string, &current_type);
    assert(result == Error_type && "Should be Error_type");

    result = sem_check_unary_op(UnaOp_plus, Type_none, &current_type);
    assert(result == Error_type && "Should be Error_type");

    result = sem_check_unary_op(UnaOp_plus, Type_int, NULL);
    assert(result == Error_internal &&  "Should be Error_internal");

    result = sem_check_unary_op(UnaOp_minus, Type_int, &current_type);
    assert(result == Error_ok && "Should be Error_ok");
    assert(current_type == Type_int && "Should be int");

    result = sem_check_unary_op(UnaOp_minus, Type_double, &current_type);
    assert(result == Error_ok && "Should be Error_ok");
    assert(current_type == Type_double && "Should be double");

    result = sem_check_unary_op(UnaOp_minus, Type_string, &current_type);
    assert(result == Error_type && "Should be Error_type");

    result = sem_check_unary_op(UnaOp_minus, Type_int, NULL);
    assert(result == Error_internal && "Should be Error_internal");

   result = sem_check_unary_op(UnaOp_minus, Type_none, &current_type);
   assert(result == Error_type && "Should be Error_type");



    // Clean up global scope and memory
    symtable_scope_pop(st);
    symtable_free(st);


    printf("\n=== All Tests Executed ===\n");
    return 0;
}

