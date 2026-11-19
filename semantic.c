// Michal Kovář
#include <stdlib.h>

#include "common.h"
#include "error.h"
#include "semantic.h"

static DataType expression_type(ASTNode* node, symtable_t* symbols);

bool accepts(DataType expected, DataType actual)
{
    return expected == actual || expected == TYPE_ANY
        || (expected == TYPE_DOUBLE && actual == TYPE_INT);
}

bool is_number(DataType type)
{
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

// Returns the symbol for a variable with the given name.
static symbol_t* lookup_variable(symtable_t* symbols, const char* name)
{
    symbol_t* variable = symtable_lookup(symbols, name);
    if (variable == NULL || variable->kind != SYM_VAR) {
        error_exit(ERR_UNDEFINED, "undefined variable '%s'", name);
    }
    return variable;
}
// Returns the return type of a function call, or exits with an error if the call is invalid.
static DataType check_call(ASTNode* call, symtable_t* symbols)
{
    const char* name = call->value;
    symbol_t* function = symtable_lookup(symbols, name);
    if (function == NULL || function->kind != SYM_FUNC) {
        error_exit(ERR_UNDEFINED, "undefined function '%s'", name);
    }
    if (function->param_count != call->child_count) {
        error_exit(ERR_ARGS, "wrong number of arguments to '%s'", name);
    }

    for (size_t i = 0; i < call->child_count; i++) {
        DataType arg_type = expression_type(call->children[i], symbols);
        if (!accepts(function->param_types[i], arg_type)) {
            error_exit(ERR_ARGS, "wrong type of argument %zu to '%s'", i + 1, name);
        }
    }
    // TODO: Zjistit návratový typ i při volání funkce bez definovaného návratového typu.
    return function->return_type;
}
// Returns the result type of a binary operation, or exits with an error if the operation is invalid.
static DataType binary_result_type(ASTOperator op, DataType left, DataType right)
{
    switch (op) {//ToDO: String operace
    case OP_ADD:       
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:

        if (!is_number(left) || !is_number(right)) {
            error_exit(ERR_TYPE, "invalid types for binary operation");
        }
        return left == TYPE_DOUBLE || right == TYPE_DOUBLE ? TYPE_DOUBLE : TYPE_INT;

    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
    case OP_EQ:
    case OP_NE: 

        if (!is_number(left) || !is_number(right)) {
            error_exit(ERR_TYPE, "invalid types for comparison");
        }
        return TYPE_BOOL;
    }
    return TYPE_UNKNOWN;
}
// Returns the type of an expression node, or exits with an error if the expression is invalid.
static DataType expression_type(ASTNode* node, symtable_t* symbols)
{
    switch (node->type) {
    case AST_LITERAL: {
        ASTLiteralData* literal = node->value;
        return literal->type;
    }
    case AST_IDENTIFIER:
        return lookup_variable(symbols, node->value)->type;

    case AST_BINARY: {
        ASTOperator op = *(ASTOperator*)node->value;
        DataType left = expression_type(node->children[0], symbols);
        DataType right = expression_type(node->children[1], symbols);
        return binary_result_type(op, left, right);
    }
    case AST_UNARY: {
        DataType operand = expression_type(node->children[0], symbols);
        if (!is_number(operand)) {
            error_exit(ERR_TYPE, "invalid type for unary operation");
        }
        return operand;
    }
    case AST_CALL:
        return check_call(node, symbols);
    default:
        return TYPE_UNKNOWN;
    }
}

static void check_block(ASTNode* block, symtable_t* symbols)
{
    for (size_t i = 0; i < block->child_count; i++) {
        ASTNode* node = block->children[i];
        switch (node->type) {
        case AST_IDENTIFIER:
        case AST_CALL:
        case AST_LITERAL:
            expression_type(node, symbols);
            break;
        case AST_VAR_DECL: {
            ASTVarDeclData* data = node->value;
            symbol_t variable = { 0 };
            variable.kind = SYM_VAR;
            variable.type = data->type;
            variable.is_mutable = data->is_mutable;

            if (node->child_count > 0) {
                DataType initial_type = expression_type(node->children[0], symbols);
                if (!data->has_explicit_type) {
                    variable.type = initial_type;
                } else if (!accepts(variable.type, initial_type)) {
                    error_exit(ERR_TYPE, "wrong initial type for '%s'", data->name);
                }
            }
            if (symtable_declare(symbols, data->name, &variable, NULL) == ST_REDEFINED) {
                error_exit(ERR_REDEFINITION, "redefined variable '%s'", data->name);
            }
            break;
        }
        case AST_ASSIGN: {
            const char* name = node->value;
            symbol_t* variable = lookup_variable(symbols, name);
            if (!variable->is_mutable) {
                error_exit(ERR_IMMUTABLE, "cannot assign to '%s'", name);
            }

            DataType value_type = expression_type(node->children[0], symbols);
            if (!accepts(variable->type, value_type)) {
                error_exit(ERR_TYPE, "wrong assigned type for '%s'", name);
            }
            break;
        }
        case AST_IF:
            // TODO
            break;
        case AST_WHILE:
            // TODO
            break;
        case AST_RETURN:
            // TODO
            break;
        case AST_UNARY:
        case AST_BINARY:
            // TODO
            break;
        default:
            break;
        }
    }
}
// Checks a function definition, including its parameters and body.
static void check_function(ASTNode* function, symtable_t* symbols)
{
    symtable_enter_scope(symbols);
    size_t param_count = function->child_count - 1;
    for (size_t i = 0; i < param_count; i++) {
        ASTParamData* param = function->children[i]->value;
        symbol_t variable = { 0 };
        variable.kind = SYM_VAR;
        variable.type = param->type;
        variable.is_mutable = false;
        if (symtable_declare(symbols, param->name, &variable, NULL) == ST_REDEFINED) {
            error_exit(ERR_REDEFINITION, "redefined variable or parameter '%s'", param->name);
        }
    }

    check_block(function->children[param_count], symbols);
    // TODO: Určit výsledek funkce return, pokud je návratový typ neznámý
    symtable_exit_scope(symbols);
}
// Registers a function in the symbol table, checking for redefinition and storing parameter types.
static void register_function(ASTNode* function, symtable_t* symbols)
{
    ASTFunctionData* data = function->value;
    symbol_t symbol = { 0 };
    symbol.kind = SYM_FUNC;
    symbol.return_type = data->return_type;
    symbol.return_explicit = data->return_type != TYPE_UNKNOWN;
    symbol.param_count = function->child_count - 1;
    DataType* types = NULL;
    if (symbol.param_count > 0) {
        types = safe_malloc(symbol.param_count * sizeof *types);
        for (size_t i = 0; i < symbol.param_count; i++) {
            ASTParamData* param = function->children[i]->value;
            types[i] = param->type;
        }
    }
    symbol.param_types = types;
    st_result_t result = symtable_declare(symbols, data->name, &symbol, NULL);
    free(types);
    if (result == ST_REDEFINED) {
        error_exit(ERR_REDEFINITION, "redefined function '%s'", data->name);
    }
}

void semantic_analyze(ASTNode* program, symtable_t* symbols)
{
    bool main_found = false;
    for (size_t i = 0; i < program->child_count; i++) {
        ASTNode* function = program->children[i];
        ASTFunctionData* data = function->value;
        register_function(function, symbols);
        if (!data->is_main) {
            continue;
        }
        if (main_found) {
            error_exit(ERR_REDEFINITION, "more than one @main");
        }
        main_found = true;
        if (function->child_count > 1) {
            error_exit(ERR_ARGS, "@main cannot have parameters");
        }
        if (data->return_type != TYPE_UNKNOWN && data->return_type != TYPE_UNIT) {
            error_exit(ERR_TYPE, "@main must return Unit");
        }
    }
    if (!main_found) {
        error_exit(ERR_UNDEFINED, "missing @main");
    }

    for (size_t i = 0; i < program->child_count; i++) {
        check_function(program->children[i], symbols);
    }
}
