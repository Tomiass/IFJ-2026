// IFJ26 compiler
// authors: Michal Kovář xkovarm01

#ifndef AST_H
#define AST_H

#include "common.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    AST_PROGRAM, // Kořen celého programu
    AST_FUNCTION, // Definice funkce (název, návratový typ, @main)
    AST_PARAM, // Parametr funkce (název, datový typ)
    AST_BLOCK, // Posloupnost příkazů
    AST_VAR_DECL, // Deklarace proměnné (val/var, název, typ, inicializace)
    AST_ASSIGN, // Přiřazení hodnoty existující proměnné
    AST_IF, // Podmínka, then a else blok
    AST_WHILE, // Cyklus (podmínka a tělo)
    AST_RETURN, // Návratová hodnota funkce
    AST_CALL, // Volání funkce (název a argumenty)
    AST_BINARY, // Binární operátor (+, -, *, /, <, ...)
    AST_UNARY, // Unární operátor (-, !)
    AST_LITERAL, // Literál (Int, Double, String, Unit, Boolean)
    AST_IDENTIFIER, // Použití identifikátoru proměnné
    AST_MEMBER // x.floor, x.toInt, x.toString
} NodeType;

typedef enum {
    OP_ADD, // +
    OP_SUB, // -
    OP_MUL, // *
    OP_DIV, // /
    OP_LT, // <
    OP_LE, // <=
    OP_GT, // >
    OP_GE, // >=
    OP_EQ, // ==
    OP_NE, // !=
    OP_AND, // &&
    OP_OR, // ||
    OP_NOT // !
} ASTOperator;

typedef struct {
    char* name;
    DataType type;
    bool is_mutable;
    bool has_explicit_type;
} ASTVarDeclData;

typedef struct {
    char* name;
    DataType return_type;
    bool is_main;
} ASTFunctionData;

typedef struct {
    char* name;
    DataType type;
} ASTParamData;

typedef struct {
    DataType type;

    union {
        long long int_value;
        double double_value;
        char* string_value;
        bool bool_value;
    } value;
} ASTLiteralData;

// AST node structure
typedef struct ASTNode {
    void* value;
    NodeType type;
    struct ASTNode** children;
    size_t child_count;
    size_t child_capacity;
    size_t list_count;
    size_t* list_sizes;
    int symbol_id;
    DataType node_data_type;
} ASTNode;

// Creates a new AST node.
// Takes ownership of value.
// value must be dynamically allocated or NULL.
// The caller must not free value after successful creation.
ASTNode* ast_create(NodeType type, void* value);

// Adds a child node to the parent.
// The parent takes ownership of the child.
void ast_add_child(ASTNode* parent, ASTNode* child);

// Recursively frees the AST and its owned values.
void ast_free(ASTNode* root);

// Adds a list size to the node's list_sizes array.
void ast_add_list_size(ASTNode* node, size_t size);
#endif // AST_H