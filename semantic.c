// authors: Michal Kovář xkovarm01, Vladyslav Bandurka xbanduv02

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "error.h"
#include "semantic.h"

#define NOT_USER_FUNCTION SIZE_MAX

typedef struct {
    bool ends_with_return;
    bool ends_with_if;
    DataType value_type;
} BlockResult;

typedef struct {
    bool* calls;
    size_t function_count;
} CallGraph;

static DataType expression_type(ASTNode* node, symtable_t* symbols);
static BlockResult check_block(ASTNode* block, symtable_t* symbols, symbol_t* function_symbol);

static bool accepts(DataType expected, DataType actual)
{
    return expected == actual || expected == TYPE_ANY || (expected == TYPE_DOUBLE && actual == TYPE_INT);
}

static bool is_number(DataType type)
{
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

static BlockResult create_result_with_type(DataType type)
{
    BlockResult result = { false, false, type };
    return result;
}

static BlockResult create_return_result(void)
{
    BlockResult result = { true, false, TYPE_UNIT };
    return result;
}

static bool ends_with_unit_or_return(BlockResult result)
{
    return result.ends_with_return || result.value_type == TYPE_UNIT;
}

static bool check_param_count(ASTNode* func, symbol_t* called_function)
{
    if (called_function->param_count != func->child_count) {
        error_exit(ERR_ARGS, "wrong number of parameters in '%s'", called_function->name);
    }
    if (called_function->list_count != func->list_count) {
        error_exit(ERR_ARGS, "wrong number of parameter lists in '%s'", called_function->name);
    }
    for (size_t i = 0; i < func->list_count; i++) {
        if (called_function->list_sizes[i] != func->list_sizes[i]) {
            error_exit(ERR_ARGS, "wrong number of parameters in list %zu of '%s'", i + 1, called_function->name);
        }
    }
    return true;
}

// Returns the return type of a function call, or exits with an error if the call is invalid.
static DataType check_call(ASTNode* call, symtable_t* symbols)
{
    const char* name = call->value;
    symbol_t* called_function = symtable_lookup(symbols, name);
    if (called_function == NULL || called_function->kind != SYM_FUNC) {
        error_exit(ERR_UNDEFINED, "undefined function '%s'", name);
    }
    check_param_count(call, called_function);
    for (size_t i = 0; i < call->child_count; i++) {
        DataType arg_type = expression_type(call->children[i], symbols);
        if (!accepts(called_function->param_types[i], arg_type)) {
            error_exit(ERR_ARGS, "wrong type of argument %zu to '%s'", i + 1, name);
        }
    }
    if (!called_function->return_explicit && called_function->body_state != FUNC_BODY_DONE) {
        error_exit(ERR_TYPE, "unknown return type of '%s'", name);
    }
    return called_function->return_type;
}

// Returns the result type of a binary operation, or exits with an error if the operation is invalid.
static DataType binary_result_type(ASTOperator op, DataType left, DataType right)
{
    bool both_numbers = is_number(left) && is_number(right);
    bool both_strings = left == TYPE_STRING && right == TYPE_STRING;
    bool both_bools = left == TYPE_BOOL && right == TYPE_BOOL;

    switch (op) {
    case OP_ADD:
        if (both_strings) {
            return TYPE_STRING; // concat
        }
        /* fallthrough */
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
        if (!both_numbers) {
            error_exit(ERR_TYPE, "invalid types for binary operation");
        }
        return left == TYPE_DOUBLE || right == TYPE_DOUBLE ? TYPE_DOUBLE : TYPE_INT;

    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
        if (!both_numbers && !both_strings) {
            error_exit(ERR_TYPE, "invalid types for comparison");
        }
        return TYPE_BOOL;

    case OP_EQ:
    case OP_NE:
        if (!both_numbers && left != right) {
            error_exit(ERR_TYPE, "invalid types for comparison");
        }
        return TYPE_BOOL;

    case OP_AND:
    case OP_OR:
        if (!both_bools) {
            error_exit(ERR_TYPE, "invalid types for logic operation");
        }
        return TYPE_BOOL;

    case OP_NOT:
        break;
    }
    error_exit(ERR_INTERNAL, "unknown binary operator");
    return TYPE_UNKNOWN;
}

// Returns the type of an expression node, or exits with an error if the expression is invalid.
static DataType expression_type(ASTNode* node, symtable_t* symbols)
{
    DataType type = TYPE_UNKNOWN;

    switch (node->type) {
    case AST_LITERAL: {
        ASTLiteralData* literal = node->value;
        type = literal->type;
        break;
    }
    case AST_IDENTIFIER: {
        symbol_t* variable = symtable_lookup(symbols, node->value);
        if (variable == NULL) {
            error_exit(ERR_UNDEFINED, "undefined identifier '%s'", (char*)node->value);
        }
        if (variable->kind == SYM_FUNC) {
            node->type = AST_CALL;
            type = check_call(node, symbols);
        } else {
            node->symbol_id = variable->unique_id;
            type = variable->type;
        }
        break;
    }
    case AST_BINARY: {
        ASTOperator op = *(ASTOperator*)node->value;
        DataType left = expression_type(node->children[0], symbols);
        DataType right = expression_type(node->children[1], symbols);
        type = binary_result_type(op, left, right);
        break;
    }
    case AST_UNARY: {
        ASTOperator op = *(ASTOperator*)node->value;
        type = expression_type(node->children[0], symbols);
        if (op == OP_NOT && type != TYPE_BOOL) {
            error_exit(ERR_TYPE, "invalid type for '!'");
        }
        if (op != OP_NOT && !is_number(type)) {
            error_exit(ERR_TYPE, "invalid type for a minus");
        }
        break;
    }
    case AST_CALL:{
        type = check_call(node, symbols);
        break;
    }
    case AST_MEMBER:{
        DataType child_type =  expression_type(node->children[0],symbols);
        if (strcmp(node->value,"length") == 0)
        {
            if (child_type != TYPE_STRING) 
            {
                error_exit(ERR_TYPE,"member .length requires String");
            }
            type = TYPE_INT;
        }
        else if (strcmp(node->value,"toInt") == 0)
        {
            if(child_type != TYPE_DOUBLE)
            {
                error_exit(ERR_TYPE,"member .toInt requires Double");
            }
            type = TYPE_INT;
        }
        else if (strcmp(node->value,"floor") == 0)
        {
            if(child_type != TYPE_DOUBLE)
            {
                error_exit(ERR_TYPE,"member .floor requires Double");
            }
            type = TYPE_DOUBLE;
        }
        else if (strcmp(node->value,"toString") == 0)
        {
            type = TYPE_STRING;
        }
        else{
            error_exit(ERR_UNDEFINED,"unknown member '.%s'",(const char *)node->value);
        }
        break;
    }
    default:
        error_exit(ERR_INTERNAL, "node %d is not an expression", (int)node->type);
    }

    node->node_data_type = type;
    return type;
}

static void check_condition(ASTNode* condition, symtable_t* symbols)
{
    if (expression_type(condition, symbols) != TYPE_BOOL) {
        error_exit(ERR_TYPE, "condition is not a comparison");
    }
}

static void check_var_declaration(ASTNode* node, symtable_t* symbols)
{
    ASTVarDeclData* data = node->value;
    symbol_t variable = { 0 };
    variable.kind = SYM_VAR;
    variable.type = data->type;
    variable.is_mutable = data->is_mutable;

    DataType initial_type = expression_type(node->children[0], symbols);
    if (!data->has_explicit_type) {
        variable.type = initial_type;
        data->type = initial_type;
    } else if (!accepts(variable.type, initial_type)) {
        error_exit(ERR_TYPE, "wrong initial type for '%s'", data->name);
    }
    symbol_t* declared = NULL;
    if (symtable_declare(symbols, data->name, &variable, &declared) == ST_REDEFINED) {
        error_exit(ERR_REDEFINITION, "redefined variable '%s'", data->name);
    }
    node->symbol_id = declared->unique_id;
    node->node_data_type = variable.type;
}

static void check_assign(ASTNode* node, symtable_t* symbols)
{
    const char* name = node->value;
    symbol_t* variable = symtable_lookup(symbols, name);
    if (variable == NULL) {
        error_exit(ERR_UNDEFINED, "undefined variable '%s'", name);
    }
    if (variable->kind != SYM_VAR || !variable->is_mutable) {
        error_exit(ERR_IMMUTABLE, "cannot assign to '%s'", name);
    }
    node->symbol_id = variable->unique_id;
    node->node_data_type = variable->type;

    DataType value_type = expression_type(node->children[0], symbols);
    if (!accepts(variable->type, value_type)) {
        error_exit(ERR_TYPE, "wrong assigned type for '%s'", name);
    }
}

static void check_return(ASTNode* node, symtable_t* symbols, symbol_t* function_symbol)
{
    DataType value_type = node->child_count > 0 ? expression_type(node->children[0], symbols) : TYPE_UNIT;

    if (function_symbol->return_type == TYPE_UNIT) {
        return;
    }
    if (node->child_count == 0) {
        error_exit(ERR_TYPE, "return without a value in '%s'", function_symbol->name);
    }
    if (!accepts(function_symbol->return_type, value_type)) {
        error_exit(ERR_TYPE, "wrong return type in '%s'", function_symbol->name);
    }
}

static BlockResult check_if(ASTNode* node, symtable_t* symbols, symbol_t* function_symbol)
{
    check_condition(node->children[0], symbols);
    BlockResult if_result = check_block(node->children[1], symbols, function_symbol);
    BlockResult else_result = node->child_count > 2 ? check_block(node->children[2], symbols, function_symbol) : create_result_with_type(TYPE_UNIT);

    BlockResult result;
    result.ends_with_return = if_result.ends_with_return && else_result.ends_with_return;
    result.ends_with_if = true;
    result.value_type = ends_with_unit_or_return(if_result) && ends_with_unit_or_return(else_result) ? TYPE_UNIT : TYPE_UNKNOWN;
    return result;
}

static void check_while(ASTNode* node, symtable_t* symbols, symbol_t* function_symbol)
{
    check_condition(node->children[0], symbols);
    check_block(node->children[1], symbols, function_symbol);
}

static BlockResult check_statement(ASTNode* node, symtable_t* symbols, symbol_t* function_symbol)
{
    switch (node->type) {
    case AST_VAR_DECL:
        check_var_declaration(node, symbols);
        return create_result_with_type(TYPE_UNIT);
    case AST_ASSIGN:
        check_assign(node, symbols);
        return create_result_with_type(TYPE_UNIT);
    case AST_IF:
        return check_if(node, symbols, function_symbol);
    case AST_WHILE:
        check_while(node, symbols, function_symbol);
        return create_result_with_type(TYPE_UNIT);
    case AST_RETURN:
        check_return(node, symbols, function_symbol);
        return create_return_result();
    default:
        return create_result_with_type(expression_type(node, symbols));
    }
}

static BlockResult check_block(ASTNode* block, symtable_t* symbols, symbol_t* function_symbol)
{
    BlockResult result = create_result_with_type(TYPE_UNIT);
    symtable_enter_scope(symbols);
    for (size_t i = 0; i < block->child_count; i++) {
        result = check_statement(block->children[i], symbols, function_symbol);
    }
    symtable_exit_scope(symbols);
    return result;
}

static bool contains_return(ASTNode* node)
{
    if (node->type == AST_RETURN) {
        return true;
    }
    for (size_t i = 0; i < node->child_count; i++) {
        if (contains_return(node->children[i])) {
            return true;
        }
    }
    return false;
}

static void check_function_result(ASTFunctionData* data, symbol_t* function_symbol, BlockResult body_result)
{
    if (function_symbol->return_explicit) {
        if (function_symbol->return_type == TYPE_UNIT || body_result.ends_with_return) {
            return;
        }
        if (body_result.ends_with_if) {
            error_exit(ERR_TYPE, "missing return in '%s'", data->name);
        }
        if (!accepts(function_symbol->return_type, body_result.value_type)) {
            error_exit(ERR_TYPE, "wrong result type of '%s'", data->name);
        }
        return;
    }

    if (body_result.ends_with_if && body_result.value_type != TYPE_UNIT) {
        error_exit(ERR_TYPE, "missing return type of '%s'", data->name);
    }
    function_symbol->return_type = body_result.value_type;
    data->return_type = body_result.value_type;
}

static void declare_parameters(ASTNode* function, symtable_t* symbols)
{
    size_t param_count = function->child_count - 1;
    for (size_t i = 0; i < param_count; i++) {
        ASTNode* param_node = function->children[i];
        ASTParamData* param = param_node->value;
        symbol_t variable = { 0 };
        variable.kind = SYM_VAR;
        variable.type = param->type;
        variable.is_mutable = false;
        symbol_t* declared = NULL;
        if (symtable_declare(symbols, param->name, &variable, &declared) == ST_REDEFINED) {
            error_exit(ERR_REDEFINITION, "redefined variable or parameter '%s'", param->name);
        }
        param_node->symbol_id = declared->unique_id;
        param_node->node_data_type = param->type;
    }
}

static void check_function(ASTNode* function, symbol_t* function_symbol, symtable_t* symbols)
{
    ASTFunctionData* data = function->value;
    ASTNode* body = function->children[function->child_count - 1];

    if (!function_symbol->return_explicit && contains_return(body)) {
        error_exit(ERR_TYPE, "missing return type of '%s'", data->name);
    }
    function_symbol->body_state = FUNC_BODY_IN_PROGRESS;

    symtable_enter_scope(symbols);
    declare_parameters(function, symbols);
    BlockResult body_result = check_block(body, symbols, function_symbol);
    symtable_exit_scope(symbols);

    check_function_result(data, function_symbol, body_result);
    function_symbol->body_state = FUNC_BODY_DONE;
}

// Registers a function in the symbol table, checking for redefinition and storing parameter types.
static symbol_t* register_function(ASTNode* function, symtable_t* symbols)
{
    ASTFunctionData* data = function->value;
    symbol_t symbol = { 0 };
    symbol.kind = SYM_FUNC;
    symbol.return_type = data->return_type;
    symbol.return_explicit = data->return_type != TYPE_UNKNOWN;
    symbol.body_state = FUNC_BODY_PENDING;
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
    symbol.list_count = function->list_count;
    symbol.list_sizes = function->list_sizes;
    symbol_t* declared = NULL;
    st_result_t result = symtable_declare(symbols, data->name, &symbol, &declared);
    free(types);
    if (result == ST_REDEFINED) {
        error_exit(ERR_REDEFINITION, "redefined function '%s'", data->name);
    }
    return declared;
}

static size_t function_index(ASTNode* program, const char* name)
{
    for (size_t i = 0; i < program->child_count; i++) {
        ASTFunctionData* data = program->children[i]->value;
        if (strcmp(data->name, name) == 0) {
            return i;
        }
    }
    return NOT_USER_FUNCTION;
}

static void collect_calls(ASTNode* program, ASTNode* node, bool* called_functions, symtable_t* symbols)
{

    bool opens_scope = node->type == AST_FUNCTION || node->type == AST_BLOCK;
    if (opens_scope) {
        symtable_enter_scope(symbols);
    }
    if (node->type == AST_FUNCTION) {
        declare_parameters(node, symbols);
    }

    if (node->type == AST_IDENTIFIER) {
        symbol_t* symbol = symtable_lookup(symbols, node->value);
        if (symbol != NULL && symbol->kind == SYM_FUNC) {
            node->type = AST_CALL;
        }
    }

    if (node->type == AST_CALL) {
        size_t index = function_index(program, node->value);
        if (index != NOT_USER_FUNCTION) {
            symbol_t* called_function = symtable_lookup(symbols, node->value);
            if (called_function != NULL && called_function->kind == SYM_FUNC) {
                check_param_count(node, called_function);
                called_functions[index] = true;
            }
        }
    }

    for (size_t i = 0; i < node->child_count; i++) {
        collect_calls(program, node->children[i], called_functions, symbols);
    }

    if (node->type == AST_VAR_DECL) {
        ASTVarDeclData* data = node->value;
        symbol_t variable = { .kind = SYM_VAR };
        symtable_declare(symbols, data->name, &variable, NULL);
    }
    if (opens_scope) {
        symtable_exit_scope(symbols);
    }
}

static bool calls_function(const CallGraph* graph, size_t caller, size_t called)
{
    return graph->calls[caller * graph->function_count + called];
}

static bool is_reachable(const CallGraph* graph, size_t from, size_t target, bool* visited)
{
    if (from == target) {
        return true;
    }
    if (visited[from]) {
        return false;
    }
    visited[from] = true;
    for (size_t called = 0; called < graph->function_count; called++) {
        if (calls_function(graph, from, called) && is_reachable(graph, called, target, visited)) {
            return true;
        }
    }
    return false;
}

static bool is_recursive(const CallGraph* graph, size_t caller, bool* visited)
{
    memset(visited, 0, graph->function_count * sizeof *visited);
    for (size_t called = 0; called < graph->function_count; called++) {
        if (calls_function(graph, caller, called) && is_reachable(graph, called, caller, visited)) {
            return true;
        }
    }
    return false;
}

static void check_recursion(ASTNode* program, symbol_t** function_symbols, const CallGraph* graph)
{
    bool* visited = safe_malloc(graph->function_count * sizeof *visited);
    for (size_t i = 0; i < graph->function_count; i++) {
        if (!function_symbols[i]->return_explicit && is_recursive(graph, i, visited)) {
            ASTFunctionData* data = program->children[i]->value;
            error_exit(ERR_TYPE, "missing return type of recursive '%s'", data->name);
        }
    }
    free(visited);
}

static void add_in_check_order(const CallGraph* graph, size_t caller, bool* visited, size_t* order, size_t* count)
{
    if (visited[caller]) {
        return;
    }
    visited[caller] = true;
    for (size_t called = 0; called < graph->function_count; called++) {
        if (calls_function(graph, caller, called)) {
            add_in_check_order(graph, called, visited, order, count);
        }
    }
    order[(*count)++] = caller;
}

void semantic_analyze(ASTNode* program, symtable_t* symbols)
{
    size_t function_count = program->child_count;
    symbol_t** function_symbols = safe_malloc((function_count + 1) * sizeof *function_symbols);

    bool main_found = false;
    for (size_t i = 0; i < function_count; i++) {
        ASTNode* function = program->children[i];
        ASTFunctionData* data = function->value;
        function_symbols[i] = register_function(function, symbols);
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

    CallGraph graph = { safe_calloc(function_count * function_count + 1, sizeof(bool)), function_count };
    for (size_t i = 0; i < function_count; i++) {
        collect_calls(program, program->children[i], &graph.calls[i * function_count], symbols);
    }
    check_recursion(program, function_symbols, &graph);

    bool* visited = safe_calloc(function_count + 1, sizeof *visited);
    size_t* order = safe_malloc((function_count + 1) * sizeof *order);
    size_t count = 0;
    for (size_t i = 0; i < function_count; i++) {
        add_in_check_order(&graph, i, visited, order, &count);
    }
    for (size_t i = 0; i < count; i++) {
        check_function(program->children[order[i]], function_symbols[order[i]], symbols);
    }

    // main return
    for (size_t i = 0; i < function_count; i++) {
        ASTFunctionData* data = program->children[i]->value;
        if (data->is_main && data->return_type != TYPE_UNIT) {
            error_exit(ERR_TYPE, "@main doesn't return Unit");
        }
    }

    free(order);
    free(visited);
    free(graph.calls);
    free(function_symbols);
}