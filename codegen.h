#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "symtable.h"




data_type_t get_node_type(const symtable_t* st, ASTNode* node);
void generate_binary(ASTNode* node,symtable_t* st);
void generate_literal(ASTNode* node);
void generate_code(ASTNode* node,symtable_t* st);


#endif 