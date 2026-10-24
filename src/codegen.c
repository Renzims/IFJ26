#include "codegen.h"

static FILE *output_stream = NULL;

void code_init(FILE *out) {
    outpit_stream = out ? out : stdout;
}

void code_generate(void) {
    if (!output_stream) return;

    fprintf(output_stream, ".IFJcode26\n");
}