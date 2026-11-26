// author: Vladyslav Bandurka xbanduv02

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "common.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"

typedef enum {
    PREC_UNADD,
    PREC_UNSUB,
    PREC_ADD,
    PREC_SUB,
    PREC_MUL,
    PREC_DIV,
    PREC_LT,
    PREC_LTE,
    PREC_GT,
    PREC_GTE,
    PREC_NEQ,
    PREC_EQT,
    PREC_L_BR,
    PREC_R_BR,
    PREC_ID,
    PREC_AND,
    PREC_OR,
    PREC_NOT,
    PREC_ET, //$ end terminal

    PREC_SHIFT, // <
    PREC_REDUCE, // >
    PREC_EQUAL, // =
    PREC_ERR
} PrecSymbols;

// < - shift
// > - reduce

static const int PRECEDENCE_TABLE[19][19] = {

    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_ERR, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_ERR, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_ERR, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_ERR, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_ERR, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_EQUAL, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR },
    { PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERR, PREC_REDUCE, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_ERR, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERR, PREC_REDUCE, PREC_ERR, PREC_REDUCE, PREC_REDUCE, PREC_ERR, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE },
    { PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERR }
};

typedef enum {
    ITEM_TERMINAL,
    ITEM_EXPR,
    ITEM_START,
} StackItemKind;

typedef struct {
    StackItemKind kind;
    PrecSymbols symbol; // only terminal has this
    ASTNode* node;
} StackItem;

typedef struct {
    StackItem* items;
    size_t count;
    size_t capacity;
} PrecStack;

static Token token_buffer;
static bool token_in_buffer = false;

static int paren_count = 0;

// helpers
static const Token* peek_token(void)
{
    if (token_in_buffer) {
        return &token_buffer;
    }

    while (paren_count > 0 && scanner_peek_token()->type == TOKEN_TYPE_EOL) {
        Token eol;
        scanner_get_token(&eol);
        token_free(&eol);
    }
    return scanner_peek_token();
}

static bool next_type_is(TokenType type)
{
    return peek_token()->type == type;
}

static bool next_keyword_is(Keyword keyword)
{
    const Token* token = peek_token();
    return token->type == TOKEN_TYPE_KEYWORD && token->keyword == keyword;
}

static Token advance_token(void)
{
    Token token;
    if (token_in_buffer) {
        token_in_buffer = false;
        token = token_buffer;
    } else {
        peek_token();
        scanner_get_token(&token);
    }

    if (token.type == TOKEN_TYPE_LPAREN) {
        paren_count++;
    } else if (token.type == TOKEN_TYPE_RPAREN && paren_count > 0) {
        paren_count--;
    }

    return token;
}

static void pushback_token(Token token)
{
    if (token_in_buffer) {
        error_exit(ERR_INTERNAL, "parser token buffer is full");
    }
    token_buffer = token;
    token_in_buffer = true;
}

static void skip_token(void)
{
    Token token = advance_token();
    token_free(&token);
}

static bool accept_token(TokenType type)
{
    if (!next_type_is(type)) {
        return false;
    }
    skip_token();
    return true;
}

static bool accept_keyword(Keyword keyword)
{
    if (!next_keyword_is(keyword)) {
        return false;
    }
    skip_token();
    return true;
}

static bool accept_identifier(const char* name)
{
    if (!next_type_is(TOKEN_TYPE_IDENTIFIER) || strcmp(peek_token()->string, name) != 0) {
        return false;
    }
    skip_token();
    return true;
}

static bool skip_eols(void)
{
    bool skipped = false;
    while (next_type_is(TOKEN_TYPE_EOL)) {
        skip_token();
        skipped = true;
    }
    return skipped;
}

static bool at_statement_end(void)
{
    return next_type_is(TOKEN_TYPE_EOL) || next_type_is(TOKEN_TYPE_SEMICOLON) || next_type_is(TOKEN_TYPE_DEDENT) || next_type_is(TOKEN_TYPE_EOF);
}

static bool is_terminal(const StackItem* item, PrecSymbols symbol)
{
    return item->kind == ITEM_TERMINAL && item->symbol == symbol;
}

static bool is_expr(const StackItem* item)
{
    return item->kind == ITEM_EXPR;
}

// presedence parser
static void stack_push(PrecStack* stack, StackItem item)
{
    if (stack->count == stack->capacity) {
        size_t capacity = stack->capacity ? stack->capacity * 2 : 16;
        StackItem* items = safe_realloc(stack->items, capacity * sizeof *items);
        stack->items = items;
        stack->capacity = capacity;
    }
    stack->items[stack->count++] = item;
}

static PrecSymbols stack_top_terminal(const PrecStack* stack)
{
    for (size_t i = stack->count; i > 0; i--) {
        if (stack->items[i - 1].kind == ITEM_TERMINAL) {
            return stack->items[i - 1].symbol;
        }
    }
    error_exit(ERR_INTERNAL, "no terminal in precedence stack");
    return PREC_ET;
}

static void stack_insert_start(PrecStack* stack)
{
    StackItem start = { ITEM_START, PREC_ET, NULL };
    if (stack->count > 0 && stack->items[stack->count - 1].kind == ITEM_EXPR) {
        StackItem expr = stack->items[--stack->count];
        stack_push(stack, start);
        stack_push(stack, expr);
    } else {
        stack_push(stack, start);
    }
}

static PrecSymbols token_to_prec_symbol(int open_parens, bool after_operand)
{
    switch (peek_token()->type) {
    case TOKEN_TYPE_PLUS:
        return after_operand ? PREC_ADD : PREC_UNADD;
    case TOKEN_TYPE_MINUS:
        return after_operand ? PREC_SUB : PREC_UNSUB;
    case TOKEN_TYPE_MUL:
        return PREC_MUL;
    case TOKEN_TYPE_DIV:
        return PREC_DIV;
    case TOKEN_TYPE_LT:
        return PREC_LT;
    case TOKEN_TYPE_LTE:
        return PREC_LTE;
    case TOKEN_TYPE_GT:
        return PREC_GT;
    case TOKEN_TYPE_GTE:
        return PREC_GTE;
    case TOKEN_TYPE_EQ:
        return PREC_EQT;
    case TOKEN_TYPE_NEQ:
        return PREC_NEQ;
    case TOKEN_TYPE_NOT:
        return PREC_NOT;
    case TOKEN_TYPE_AND:
        return PREC_AND;
    case TOKEN_TYPE_OR:
        return PREC_OR;
    case TOKEN_TYPE_LPAREN:
        return PREC_L_BR;
    case TOKEN_TYPE_RPAREN:
        return open_parens > 0 ? PREC_R_BR : PREC_ET;
    case TOKEN_TYPE_INT:
    case TOKEN_TYPE_DOUBLE:
    case TOKEN_TYPE_STRING:
    case TOKEN_TYPE_STRING_BLOCK:
    case TOKEN_TYPE_IDENTIFIER:
        return PREC_ID;
    case TOKEN_TYPE_KEYWORD:
        return next_keyword_is(KEYWORD_TRUE) || next_keyword_is(KEYWORD_FALSE) ? PREC_ID : PREC_ET;
    default:
        return PREC_ET;
    }
}

static const char* remove_underscores(char* str)
{
    char* out = str;
    for (const char* in = str; *in != '\0'; in++) {
        if (*in != '_') {
            *out++ = *in;
        }
    }
    *out = '\0';
    return str;
}

static ASTNode* make_operand_node(Token* token)
{
    if (token->type == TOKEN_TYPE_IDENTIFIER) {
        return ast_create(AST_IDENTIFIER, token->string);
    }

    ASTLiteralData* data = safe_malloc(sizeof *data);
    switch (token->type) {
    case TOKEN_TYPE_INT:
        data->type = TYPE_INT;
        data->value.int_value = strtoll(remove_underscores(token->string), NULL, 10);
        token_free(token);
        break;
    case TOKEN_TYPE_DOUBLE:
        data->type = TYPE_DOUBLE;
        data->value.double_value = strtod(remove_underscores(token->string), NULL);
        if (isinf(data->value.double_value)) {
            error_exit(ERR_LEXICAL, "line %d: decimal literal is too large", token->line);
        }
        token_free(token);
        break;
    case TOKEN_TYPE_KEYWORD:
        data->type = TYPE_BOOL;
        data->value.bool_value = token->keyword == KEYWORD_TRUE;
        break;
    default:
        data->type = TYPE_STRING;
        data->value.string_value = token->string;
        break;
    }
    return ast_create(AST_LITERAL, data);
}

static bool prec_to_binary_operator(PrecSymbols symbol, ASTOperator* op)
{
    switch (symbol) {
    case PREC_ADD:
        *op = OP_ADD;
        return true;
    case PREC_SUB:
        *op = OP_SUB;
        return true;
    case PREC_MUL:
        *op = OP_MUL;
        return true;
    case PREC_DIV:
        *op = OP_DIV;
        return true;
    case PREC_LT:
        *op = OP_LT;
        return true;
    case PREC_LTE:
        *op = OP_LE;
        return true;
    case PREC_GT:
        *op = OP_GT;
        return true;
    case PREC_GTE:
        *op = OP_GE;
        return true;
    case PREC_EQT:
        *op = OP_EQ;
        return true;
    case PREC_NEQ:
        *op = OP_NE;
        return true;
    case PREC_AND:
        *op = OP_AND;
        return true;
    case PREC_OR:
        *op = OP_OR;
        return true;
    default:
        return false;
    }
}

static bool prec_to_unary_operator(PrecSymbols symbol, ASTOperator* op)
{
    switch (symbol) {
    case PREC_UNADD:
        *op = OP_ADD;
        return true;
    case PREC_UNSUB:
        *op = OP_SUB;
        return true;
    case PREC_NOT:
        *op = OP_NOT;
        return true;
    default:
        return false;
    }
}

static ASTNode* make_operator_node(NodeType type, ASTOperator op)
{
    ASTOperator* value = safe_malloc(sizeof *value);
    *value = op;
    return ast_create(type, value);
}

static void reduce(PrecStack* stack)
{
    size_t start = stack->count;
    while (start > 0 && stack->items[start - 1].kind != ITEM_START) {
        start--;
    }
    if (start == 0) {
        error_exit(ERR_SYNTAX, "line %d: invalid expression", peek_token()->line);
    }

    StackItem* top = &stack->items[start];
    size_t len = stack->count - start;
    ASTNode* result = NULL;
    ASTOperator op = OP_ADD;

    if (len == 1 && is_terminal(&top[0], PREC_ID)) {
        result = top[0].node;
    } else if (len == 2 && is_expr(&top[1]) && top[0].kind == ITEM_TERMINAL && prec_to_unary_operator(top[0].symbol, &op)) {
        result = make_operator_node(AST_UNARY, op);
        ast_add_child(result, top[1].node);
    } else if (len == 3 && is_expr(&top[0]) && is_expr(&top[2]) && top[1].kind == ITEM_TERMINAL && prec_to_binary_operator(top[1].symbol, &op)) {
        result = make_operator_node(AST_BINARY, op);
        ast_add_child(result, top[0].node);
        ast_add_child(result, top[2].node);
    } else if (len == 2 && is_terminal(&top[0], PREC_L_BR) && is_terminal(&top[1], PREC_R_BR)) {
        ASTLiteralData* data = safe_malloc(sizeof *data);
        data->type = TYPE_UNIT;
        data->value.string_value = NULL;
        result = ast_create(AST_LITERAL, data);
    } else if (len == 3 && is_terminal(&top[0], PREC_L_BR) && is_expr(&top[1]) && is_terminal(&top[2], PREC_R_BR)) {
        result = top[1].node;
    } else {
        error_exit(ERR_SYNTAX, "line %d: invalid expression", peek_token()->line);
    }

    stack->count = start - 1;
    StackItem expr = { ITEM_EXPR, PREC_ET, result };
    stack_push(stack, expr);
}

static ASTNode* parse_call(char* name);

static ASTNode* parse_expression(void)
{
    PrecStack stack = { NULL, 0, 0 };
    StackItem bottom = { ITEM_TERMINAL, PREC_ET, NULL };
    stack_push(&stack, bottom);

    int open_parens = 0;
    bool after_operand = false;

    while (true) {
        PrecSymbols input = token_to_prec_symbol(open_parens, after_operand);
        PrecSymbols top = stack_top_terminal(&stack);

        if (input == PREC_ET && top == PREC_ET) {
            break;
        }

        int action = PRECEDENCE_TABLE[top][input];
        if (action == PREC_REDUCE) {
            reduce(&stack);
            continue;
        }
        if (action != PREC_SHIFT && action != PREC_EQUAL) {
            if (input == PREC_ET && open_parens > 0) {
                error_exit(ERR_SYNTAX, "line %d: ')' is missing", peek_token()->line);
            }
            error_exit(ERR_SYNTAX, "line %d: invalid expression", peek_token()->line);
        }

        if (action == PREC_SHIFT) {
            stack_insert_start(&stack);
        }
        Token token = advance_token();
        StackItem item = { ITEM_TERMINAL, input, NULL };
        if (token.type == TOKEN_TYPE_IDENTIFIER && next_type_is(TOKEN_TYPE_LPAREN)) {
            item.node = parse_call(token.string);
        } else if (input == PREC_ID) {
            item.node = make_operand_node(&token);
        } else {
            token_free(&token);
        }
        stack_push(&stack, item);

        if (input == PREC_L_BR) {
            open_parens++;
        } else if (input == PREC_R_BR) {
            open_parens--;
        }
        after_operand = input == PREC_ID || input == PREC_R_BR;

        if (after_operand && next_type_is(TOKEN_TYPE_DOT)) {
            reduce(&stack);
            StackItem* operand = &stack.items[stack.count - 1];

            while (accept_token(TOKEN_TYPE_DOT)) {
                if (!next_type_is(TOKEN_TYPE_IDENTIFIER)) {
                    error_exit(ERR_SYNTAX, "line %d: expected member name after '.'", peek_token()->line);
                }

                Token name = advance_token();
                ASTNode* member = ast_create(AST_MEMBER, name.string);
                ast_add_child(member, operand->node);
                operand->node = member;
            }
        }
    }

    if (stack.count != 2 || stack.items[1].kind != ITEM_EXPR) {
        error_exit(ERR_SYNTAX, "line %d: not an expression", peek_token()->line);
    }
    ASTNode* result = stack.items[1].node;
    free(stack.items);
    return result;
}

// parsing declarations
static void parse_prolog(void);
static void parse_func_list(ASTNode* root);
static bool parse_main(void);
static ASTNode* parse_func_def(void);
static void parse_param_list(ASTNode* func);
static DataType parse_type(void);
static ASTNode* parse_func_body(void);
static ASTNode* parse_block(void);
static ASTNode* parse_statement(void);
static ASTNode* parse_vardef(void);
static ASTNode* parse_assign(char* name);
static ASTNode* parse_return(void);
static void parse_arg_list(ASTNode* call);
static ASTNode* parse_if(void);
static ASTNode* parse_while(void);
static ASTNode* parse_expression(void);
static void expect_statement_end(void);

static void parse_prolog(void)
{
    skip_eols();
    bool valid = accept_keyword(KEYWORD_IMPORT) && accept_identifier("ifj26") && accept_token(TOKEN_TYPE_DOT) && accept_token(TOKEN_TYPE_MUL) && (next_type_is(TOKEN_TYPE_EOL) || next_type_is(TOKEN_TYPE_EOF));
    if (!valid) {
        error_exit(ERR_SYNTAX, "line %d: expected prolog 'import ifj26.*'", peek_token()->line);
    }
}

static void parse_func_list(ASTNode* root)
{
    while (true) {
        skip_eols();
        if (next_type_is(TOKEN_TYPE_EOF)) {
            return;
        }
        ast_add_child(root, parse_func_def());
    }
}

static bool parse_main(void)
{
    if (!next_type_is(TOKEN_TYPE_AT)) {
        return false;
    }
    Token main_token = advance_token();
    bool is_main = main_token.string != NULL && strcmp(main_token.string, "main") == 0;
    token_free(&main_token);
    if (!is_main) {
        error_exit(ERR_SYNTAX, "line %d: expected main after '@'", main_token.line);
    }
    skip_eols();
    return true;
}

static ASTNode* parse_func_def(void)
{
    ASTFunctionData* data = safe_malloc(sizeof *data);
    data->is_main = parse_main();
    if (!accept_keyword(KEYWORD_DEF)) {
        error_exit(ERR_SYNTAX, "line %d: expected function definition", peek_token()->line);
    }
    if (!next_type_is(TOKEN_TYPE_IDENTIFIER)) {
        error_exit(ERR_SYNTAX, "line %d: expected function name", peek_token()->line);
    }
    data->name = advance_token().string;
    data->return_type = TYPE_UNKNOWN;

    ASTNode* func = ast_create(AST_FUNCTION, data);
    // MIchal Kovář
    while (next_type_is(TOKEN_TYPE_LPAREN)) {
        size_t before = func->child_count;
        parse_param_list(func);
        ast_add_list_size(func, func->child_count - before);
    }
    //
    if (accept_token(TOKEN_TYPE_COLON)) {
        data->return_type = parse_type();
    }
    if (!accept_token(TOKEN_TYPE_ASSIGN)) {
        error_exit(ERR_SYNTAX, "line %d: expected '=' before function body", peek_token()->line);
    }

    ast_add_child(func, parse_func_body());
    return func;
}

static void parse_param_list(ASTNode* func)
{
    if (!accept_token(TOKEN_TYPE_LPAREN)) {
        error_exit(ERR_SYNTAX, "line %d: expected '(' after function name", peek_token()->line);
    }
    if (accept_token(TOKEN_TYPE_RPAREN)) {
        return;
    }

    while (true) {
        ASTParamData* param = safe_malloc(sizeof *param);
        if (!next_type_is(TOKEN_TYPE_IDENTIFIER)) {
            error_exit(ERR_SYNTAX, "line %d: expected parameter name", peek_token()->line);
        }
        param->name = advance_token().string;
        if (!accept_token(TOKEN_TYPE_COLON)) {
            error_exit(ERR_SYNTAX, "line %d: expected ':' after parameter name", peek_token()->line);
        }
        param->type = parse_type();
        ast_add_child(func, ast_create(AST_PARAM, param));

        int comma_line = peek_token()->line;
        if (accept_token(TOKEN_TYPE_COMMA)) {
            if (!next_type_is(TOKEN_TYPE_RPAREN)) {
                continue;
            }
            if (peek_token()->line == comma_line) {
                error_exit(ERR_SYNTAX, "line %d: unexpected ',' in parameters", peek_token()->line);
            }
            skip_token();
            return;
        }
        if (!accept_token(TOKEN_TYPE_RPAREN)) {
            error_exit(ERR_SYNTAX, "line %d: expected ',' or ')' in parameters", peek_token()->line);
        }
        return;
    }
}

static DataType parse_type(void)
{
    const Token* token = peek_token();
    DataType type = TYPE_UNKNOWN;

    if (token->type == TOKEN_TYPE_KEYWORD) {
        switch (token->keyword) {
        case KEYWORD_INT:
            type = TYPE_INT;
            break;
        case KEYWORD_DOUBLE:
            type = TYPE_DOUBLE;
            break;
        case KEYWORD_STRING:
            type = TYPE_STRING;
            break;
        case KEYWORD_UNIT:
            type = TYPE_UNIT;
            break;
        case KEYWORD_BOOL:
            type = TYPE_BOOL;
            break;
        default:
            break;
        }
    }
    if (type == TYPE_UNKNOWN) {
        if (token->type == TOKEN_TYPE_IDENTIFIER) {
            error_exit(ERR_UNDEFINED, "line %d: unknown type", token->line);
        }
        error_exit(ERR_SYNTAX, "line %d: expected a type", token->line);
    }
    skip_token();
    return type;
}

static ASTNode* parse_func_body(void)
{
    if (next_type_is(TOKEN_TYPE_EOL) || next_type_is(TOKEN_TYPE_INDENT)) {
        return parse_block();
    }
    ASTNode* block = ast_create(AST_BLOCK, NULL);
    ast_add_child(block, parse_expression());
    if (!next_type_is(TOKEN_TYPE_EOL) && !next_type_is(TOKEN_TYPE_EOF)) {
        error_exit(ERR_SYNTAX, "line %d: expected eol after function body", peek_token()->line);
    }
    return block;
}

static ASTNode* parse_block(void)
{
    if (!next_type_is(TOKEN_TYPE_EOL) && !next_type_is(TOKEN_TYPE_INDENT)) {
        error_exit(ERR_SYNTAX, "line %d: expected eol before an indented block", peek_token()->line);
    }
    skip_eols();
    if (!accept_token(TOKEN_TYPE_INDENT)) {
        error_exit(ERR_SYNTAX, "line %d: expected an indented block", peek_token()->line);
    }

    ASTNode* block = ast_create(AST_BLOCK, NULL);
    while (true) {
        skip_eols();
        if (next_type_is(TOKEN_TYPE_DEDENT) || next_type_is(TOKEN_TYPE_EOF)) {
            if (block->child_count == 0) {
                error_exit(ERR_SYNTAX, "line %d: empty block", peek_token()->line);
            }
            accept_token(TOKEN_TYPE_DEDENT);
            return block;
        }

        ASTNode* stmt = parse_statement();
        ast_add_child(block, stmt);
        if (stmt->type != AST_IF && stmt->type != AST_WHILE) {
            expect_statement_end();
        }
    }
}

static ASTNode* parse_statement(void)
{
    const Token* token = peek_token();

    if (token->type == TOKEN_TYPE_KEYWORD) {
        switch (token->keyword) {
        case KEYWORD_VAL:
        case KEYWORD_VAR:
            return parse_vardef();
        case KEYWORD_RETURN:
            return parse_return();
        case KEYWORD_IF:
            return parse_if();
        case KEYWORD_WHILE:
            return parse_while();
        case KEYWORD_TRUE:
        case KEYWORD_FALSE:
            return parse_expression();
        default:
            error_exit(ERR_SYNTAX, "line %d: expected a statement", token->line);
            return NULL;
        }
    }

    if (token->type == TOKEN_TYPE_PLUS || token->type == TOKEN_TYPE_MINUS || token->type == TOKEN_TYPE_NOT) {
        error_exit(ERR_SYNTAX, "line %d: a statement can't start with an operator", token->line);
    }

    if (token->type == TOKEN_TYPE_IDENTIFIER) {
        Token id = advance_token();
        if (next_type_is(TOKEN_TYPE_ASSIGN)) {
            return parse_assign(id.string);
        }
        pushback_token(id);
    }
    return parse_expression();
}

static ASTNode* parse_vardef(void)
{
    ASTVarDeclData* data = safe_malloc(sizeof *data);
    data->is_mutable = next_keyword_is(KEYWORD_VAR);
    skip_token();
    if (!next_type_is(TOKEN_TYPE_IDENTIFIER)) {
        error_exit(ERR_SYNTAX, "line %d: expected variable name", peek_token()->line);
    }
    data->name = advance_token().string;
    data->type = TYPE_UNKNOWN;
    data->has_explicit_type = false;

    ASTNode* decl = ast_create(AST_VAR_DECL, data);

    if (accept_token(TOKEN_TYPE_COLON)) {
        data->type = parse_type();
        data->has_explicit_type = true;
    }
    if (!accept_token(TOKEN_TYPE_ASSIGN)) {
        error_exit(ERR_SYNTAX, "line %d: uninitialized variable", peek_token()->line);
    }

    ast_add_child(decl, parse_expression());
    return decl;
}

static ASTNode* parse_assign(char* name)
{
    ASTNode* assign = ast_create(AST_ASSIGN, name);
    skip_token();
    ast_add_child(assign, parse_expression());
    return assign;
}

static ASTNode* parse_return(void)
{
    skip_token();
    ASTNode* ret = ast_create(AST_RETURN, NULL);
    if (!at_statement_end()) {
        ast_add_child(ret, parse_expression());
    }
    return ret;
}

static void parse_arg_list(ASTNode* call)
{
    skip_token();
    if (accept_token(TOKEN_TYPE_RPAREN)) {
        return;
    }

    while (true) {
        ast_add_child(call, parse_expression());

        int comma_line = peek_token()->line;
        if (accept_token(TOKEN_TYPE_COMMA)) {
            if (!next_type_is(TOKEN_TYPE_RPAREN)) {
                continue;
            }
            if (peek_token()->line == comma_line) {
                error_exit(ERR_SYNTAX, "line %d: unexpected ',' in arguments", peek_token()->line);
            }
            skip_token();
            return;
        }
        if (!accept_token(TOKEN_TYPE_RPAREN)) {
            error_exit(ERR_SYNTAX, "line %d: expected ',' or ')' in arguments", peek_token()->line);
        }
        return;
    }
}

static ASTNode* parse_call(char* name)
{
    ASTNode* call = ast_create(AST_CALL, name);
    // Michal Kovář
    while (next_type_is(TOKEN_TYPE_LPAREN)) {
        size_t before = call->child_count;
        parse_arg_list(call);
        ast_add_list_size(call, call->child_count - before);
    }
    //
    return call;
}

static ASTNode* parse_if(void)
{
    skip_token();
    ASTNode* node = ast_create(AST_IF, NULL);
    ast_add_child(node, parse_expression());
    if (!accept_keyword(KEYWORD_THEN)) {
        error_exit(ERR_SYNTAX, "line %d: expected 'then' after the condition", peek_token()->line);
    }
    ast_add_child(node, parse_block());

    skip_eols();
    if (!accept_keyword(KEYWORD_ELSE)) {
        return node;
    }
    if (next_keyword_is(KEYWORD_IF)) {
        ASTNode* else_block = ast_create(AST_BLOCK, NULL);
        ast_add_child(else_block, parse_if());
        ast_add_child(node, else_block);
        return node;
    }
    ast_add_child(node, parse_block());
    return node;
}

static ASTNode* parse_while(void)
{
    skip_token();
    ASTNode* node = ast_create(AST_WHILE, NULL);
    ast_add_child(node, parse_expression());
    if (!accept_keyword(KEYWORD_DO)) {
        error_exit(ERR_SYNTAX, "line %d: expected 'do' after the condition", peek_token()->line);
    }
    ast_add_child(node, parse_block());
    return node;
}

static void expect_statement_end(void)
{
    if (accept_token(TOKEN_TYPE_SEMICOLON)) {
        if (at_statement_end()) {
            error_exit(ERR_SYNTAX, "line %d: expected a statement after ';'", peek_token()->line);
        }
        return;
    }
    if (next_type_is(TOKEN_TYPE_EOL) || next_type_is(TOKEN_TYPE_DEDENT) || next_type_is(TOKEN_TYPE_EOF)) {
        return;
    }
    error_exit(ERR_SYNTAX, "line %d: expected eol or ';' after statement", peek_token()->line);
}

ASTNode* parser_parse(void)
{
    parse_prolog();
    ASTNode* root = ast_create(AST_PROGRAM, NULL);
    parse_func_list(root);
    return root;
}