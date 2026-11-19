#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "ast.h"
#include "symtable.h"




data_type_t get_node_type(const symtable_t* st, ASTNode* node);
void generate_binary(ASTNode* node,symtable_t* st);
void generate_literal(ASTNode* node);
void generate_code(ASTNode* node,symtable_t* st);
void generate_assign(ASTNode* node, symtable_t* st);
void generate_if(ASTNode* node, symtable_t* st);
void generate_while(ASTNode* node,symtable_t* st);
void generate_return(ASTNode* node,symtable_t* st);
void generate_function(ASTNode* node,symtable_t* st);
void escaped_string(const char* str);
void generate_identifier(ASTNode* node, symtable_t* st);
void generate_block(ASTNode* node,symtable_t* st);
void generate_program(ASTNode* node, symtable_t* st);
void generate_var_decl(ASTNode* node, symtable_t* st);
void generate_builtin_functions(ASTNode* node,symtable_t* st,const char* func_name);
void generate_call(ASTNode* node,symtable_t* st);

#endif 