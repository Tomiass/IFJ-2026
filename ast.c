// author: Michal Kovář xkovarm01

#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "common.h"
#include "error.h"

// Michal Kovář

ASTNode* ast_create(NodeType type, void* value)
{
    ASTNode* node = safe_malloc(sizeof(ASTNode));
    node->type = type;
    node->value = value;
    node->children = NULL;
    node->child_count = 0;
    node->child_capacity = 0;
    node->symbol_id = 0;
    node->node_data_type = TYPE_UNKNOWN;
    return node;
}

void ast_add_child(ASTNode* parent, ASTNode* child)
{

    if (parent == NULL || child == NULL) {
        error_exit(ERR_INTERNAL, "AST: NULL parent or child");
    }
    if (parent->child_count >= parent->child_capacity) {
        size_t new_capacity = parent->child_capacity ? parent->child_capacity * 2 : 4;

        ASTNode** tmp = safe_realloc(parent->children, new_capacity * sizeof(*tmp));

        parent->children = tmp;
        parent->child_capacity = new_capacity;
    }

    parent->children[parent->child_count++] = child;
}
void ast_free(ASTNode* root)
{
    if (root == NULL) {
        return;
    }

    // Free child nodes
    for (size_t i = 0; i < root->child_count; i++) {
        ast_free(root->children[i]);
    }

    // Free node specific data
    if (root->value != NULL) {
        switch (root->type) {
        case AST_FUNCTION:
            free(((ASTFunctionData*)root->value)->name);
            break;

        case AST_PARAM:
            free(((ASTParamData*)root->value)->name);
            break;

        case AST_VAR_DECL:
            free(((ASTVarDeclData*)root->value)->name);
            break;

        case AST_LITERAL: {
            ASTLiteralData* data = root->value;

            if (data->type == TYPE_STRING) {
                free(data->value.string_value);
            }
            break;
        }

        default:
            break;
        }

        free(root->value);
    }

    // Free array and node
    free(root->children);
    free(root);
}