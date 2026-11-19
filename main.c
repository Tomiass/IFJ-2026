#include <stdio.h>

#include "ast.h"
#include "parser.h"
#include "semantic.h"

extern FILE* source_file;

int main(void)
{
    source_file = stdin;
    ASTNode* program = parser_parse();
    symtable_t* symbols = symtable_init();

    semantic_analyze(program, symbols);
    // generate_program(program, symbols);

    symtable_free(symbols);
    ast_free(program);
    return 0;
}