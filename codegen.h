// IFJ26 compiler
// authors: Tomáš Teplan xteplat00

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "symtable.h"

// Writes the IFJcode26 program for an analysed AST to stdout.
// symbols must be the table semantic_analyze() filled (function return types are read from it).
void generate_program(ASTNode* program, const symtable_t* symbols);

#endif
