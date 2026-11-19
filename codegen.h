#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "symtable.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void escaped_string(const char* str);
static void generate_code(ASTNode* node);
static void generate_block(ASTNode* node);
static void generate_if(ASTNode* node);
static void generate_while(ASTNode* node);
static void generate_return(ASTNode* node);
static void generate_function(ASTNode* node);
static void generate_call(ASTNode* node);
static void generate_binary(ASTNode* node);
static void generate_unary(ASTNode* node);
static void generate_literal(ASTNode* node);
static void generate_identifier(ASTNode* node);
static void generate_var_decl(ASTNode* node);
static void generate_assign(ASTNode* node);

#endif