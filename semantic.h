// IFJ26 compiler
// authors: Michal Kovář xkovarm01, Vladyslav Bandurka xbanduv00

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

void semantic_analyze(ASTNode* program, symtable_t* symbols);

#endif