// author: Tomáš Teplan xteplat00

#include "codegen.h"
#include "common.h"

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

static ASTNode* gen_program = NULL;
static const symtable_t* gen_symbols = NULL;
static ASTNode* curr_func = NULL;
static ASTFunctionData* curr_func_data = NULL;

static int if_cnt = 0;
static int while_cnt = 0;
static int print_cnt = 0;
static int read_cnt = 0;
static int ord_cnt = 0;
static int substr_cnt = 0;
static int logic_cnt = 0;
static int to_str_cnt = 0;
static int floor_cnt = 0;

// helper function for string handling
static void escaped_string(const char* str)
{

    if (str == NULL)
        return;

    for (int i = 0; str[i] != '\0'; i++) {

        const unsigned char c = (unsigned char)str[i];
        if (c <= 32 || c == 35 || c == 92) {
            printf("\\%03d", (unsigned)c);
        } else {
            putchar((int)c);
        }
    }
}
// helper func to get expr type from node, added fallback for not yet assigned nodes, sohuld be aight
static DataType expression_type(const ASTNode* node)
{

    if (node == NULL)
        return TYPE_UNKNOWN;

    if (node->node_data_type != TYPE_UNKNOWN)
        return node->node_data_type;

    switch (node->type) {

    case AST_LITERAL: { // better to have brackets when decl isnide of case
        const ASTLiteralData* literal = (const ASTLiteralData*)node->value;
        return literal != NULL ? literal->type : TYPE_UNKNOWN;
    }
    case AST_VAR_DECL: {
        const ASTVarDeclData* decl = (const ASTVarDeclData*)node->value;
        return decl != NULL ? decl->type : TYPE_UNKNOWN;
    }
    case AST_PARAM: {
        const ASTParamData* param = (const ASTParamData*)node->value;
        return param != NULL ? param->type : TYPE_UNKNOWN;
    }
    default:
        return TYPE_UNKNOWN;
    }
}

// conversion of Int to Double, should be on top of stack
static void promote_stack_value(const ASTNode* expr, DataType expected_type)
{

    if (expr != NULL && expression_type(expr) == TYPE_INT && expected_type == TYPE_DOUBLE) {
        printf("INT2FLOATS\n");
    }
}

// the same but i need it for bin ops
static void promote_num_pair(DataType left, DataType right)
{

    if (!((left == TYPE_INT && right == TYPE_DOUBLE) || (left == TYPE_DOUBLE && right == TYPE_INT))) {
        return;
    }
    // get them off the stack to convert
    printf("POPS GF@%%cg_rhs\n");
    printf("POPS GF@%%cg_lhs\n");
    // put them back
    printf("PUSHS GF@%%cg_lhs\n");
    if (left == TYPE_INT) {
        printf("INT2FLOATS\n");
    }

    printf("PUSHS GF@%%cg_rhs\n");
    if (right == TYPE_INT) {
        printf("INT2FLOATS\n");
    }
}

static const symbol_t* lookup_func_sym(const char* name)
{

    if (gen_symbols == NULL || name == NULL)
        return NULL;

    symbol_t* symbol = symtable_lookup(gen_symbols, name);
    if (symbol == NULL || symbol->kind != SYM_FUNC)
        return NULL;

    return symbol;
}

static DataType curr_func_ret_type(void)
{

    if (curr_func_data != NULL) {
        // from symtable
        const symbol_t* symbol = lookup_func_sym(curr_func_data->name);
        if (symbol != NULL && symbol->return_type != TYPE_UNKNOWN)
            return symbol->return_type;

        // when isnt in symtable maybe in ASTFuncData???
        if (curr_func_data->return_type != TYPE_UNKNOWN)
            return curr_func_data->return_type;
    }
    // maybe node datatype?
    if (curr_func != NULL && curr_func->node_data_type != TYPE_UNKNOWN)
        return curr_func->node_data_type;

    return TYPE_UNKNOWN;
}

// could be when the last param of func decides its return type
static bool node_produces_value(const ASTNode* node)
{

    if (node == NULL)
        return false;

    switch (node->type) {

    case AST_LITERAL:
    case AST_IDENTIFIER:
    case AST_BINARY:
    case AST_UNARY:
    case AST_CALL:
    case AST_MEMBER:
        return true;
    default:
        return false;
    }
}
// finding symtype BY ID!!! couse of same named vars
static DataType find_symbol_type(const ASTNode* node, int symbol_id)
{
    if (node == NULL || symbol_id < 0) {
        return TYPE_UNKNOWN;
    }

    if (node->type == AST_FUNCTION && node != curr_func) {
        return TYPE_UNKNOWN;
    }

    if (node->symbol_id == symbol_id) {
        if (node->type == AST_VAR_DECL || node->type == AST_PARAM) {
            DataType type = expression_type(node);
            if (type != TYPE_UNKNOWN) {
                return type;
            }
        }
    }

    for (size_t i = 0; i < node->child_count; ++i) {
        DataType found = find_symbol_type(node->children[i], symbol_id);
        if (found != TYPE_UNKNOWN) {
            return found;
        }
    }

    return TYPE_UNKNOWN;
}
// could be useful? searches through program node children and tryna find name
static ASTNode* find_func_ast(const char* name)
{

    if (gen_program == NULL || name == NULL)
        return NULL;

    for (size_t i = 0; i < gen_program->child_count; i++) {
        ASTNode* possible = gen_program->children[i]; // need some tmp
        if (possible == NULL || possible->type != AST_FUNCTION)
            continue;

        ASTFunctionData* data = (ASTFunctionData*)possible->value;
        if (data->name != NULL && data != NULL && (strcmp(data->name, name) == 0))
            return possible;
    }

    return NULL;
}
// idx 0 rets param a, idx 1 rets param b .......
static ASTNode* function_param_at(ASTNode* function, size_t param_index)
{
    if (function == NULL) {
        return NULL;
    }

    size_t current = 0;
    for (size_t i = 0; i < function->child_count; ++i) {
        ASTNode* child = function->children[i];
        if (child != NULL && child->type == AST_PARAM) {
            if (current == param_index) {
                return child;
            }
            ++current;
        }
    }

    return NULL;
}
// recursively walks AST and defined frames with variables, should be more cleaner than before
static void emit_local_defvars(ASTNode* node)
{
    if (node == NULL || node->type == AST_FUNCTION)
        return;

    if (node->type == AST_VAR_DECL && node->symbol_id >= 0)
        printf("DEFVAR LF@v%d\n", node->symbol_id);

    for (size_t i = 0; i < node->child_count; ++i) {
        emit_local_defvars(node->children[i]);
    }
}

static void emit_function_parameters(ASTNode* function)
{
    size_t param_index = 0;

    for (size_t i = 0; i < function->child_count; ++i) {
        ASTNode* param_node = function->children[i];
        if (param_node == NULL || param_node->type != AST_PARAM)
            continue;

        if (param_node->symbol_id >= 0) {
            printf("DEFVAR LF@v%d\n", param_node->symbol_id);
            printf("MOVE LF@v%d LF@%%%zu\n", param_node->symbol_id, param_index);
        }
        param_index++;
    }
}

// for if, while bodyes
static void generate_statement(ASTNode* node)
{
    generate_code(node);
    if (node_produces_value(node)) {
        printf("POPS GF@%%tmp\n");
    }
}
static void generate_top_level_statement(ASTNode* node, bool is_last)
{

    if (node == NULL)
        return;
    if (is_last && node_produces_value(node)) {
        generate_code(node);

        const DataType return_type = curr_func_ret_type();
        if (return_type == TYPE_UNIT) {
            printf("POPS GF@%%tmp\n"); // unit should discard expression result
        } else {
            promote_stack_value(node, return_type); // convenrts to returntype
            printf("POPS LF@%%ret\n");
        }
        return;
    }

    generate_code(node);
    if (node_produces_value(node))
        printf("POPS GF@%%tmp\n");
}

static void generate_top_level_body(ASTNode* body)
{

    if (body == NULL)
        return;

    if (body->type != AST_BLOCK) {
        generate_top_level_statement(body, true);
        return;
    }

    for (size_t i = 0; i < body->child_count; i++) {
        generate_top_level_statement(body->children[i], i + 1 == body->child_count);
    }
}

// should only leave one value on the stack
static bool generate_builtin_call(ASTNode* node, const char* name)
{
    if (strcmp(name, "print") == 0) {
        if (node->child_count > 0) {
            generate_code(node->children[0]);
        } else {
            // should be rejected before tho
            printf("PUSHS nil@nil\n");
        }

        printf("POPS GF@%%tmp\n");
        printf("TYPE GF@%%tmp_type GF@%%tmp\n");

        const int id = print_cnt++;
        printf("JUMPIFEQ $cg_print_nil_%d GF@%%tmp_type string@nil\n", id);
        printf("WRITE GF@%%tmp\n");
        printf("JUMP $cg_print_end_%d\n", id);
        printf("LABEL $cg_print_nil_%d\n", id);
        printf("WRITE string@()\n");
        printf("LABEL $cg_print_end_%d\n", id);

        // print(value): Unit
        printf("PUSHS nil@nil\n");
        return true;
    }

    if (strcmp(name, "readInt") == 0 || strcmp(name, "readDouble") == 0 || strcmp(name, "readLine") == 0 || strcmp(name, "readBoolean") == 0) {
        const char* target_type = "int";
        if (strcmp(name, "readDouble") == 0) {
            target_type = "float";
        } else if (strcmp(name, "readLine") == 0) {
            target_type = "string";
        } else if (strcmp(name, "readBoolean") == 0) {
            target_type = "bool";
        }

        const int id = read_cnt++;
        printf("READ GF@%%tmp %s\n", target_type);
        printf("TYPE GF@%%tmp_type GF@%%tmp\n");
        printf("JUMPIFEQ $cg_read_nil_%d GF@%%tmp_type string@nil\n", id);
        printf("PUSHS GF@%%tmp\n");
        printf("JUMP $cg_read_end_%d\n", id);
        printf("LABEL $cg_read_nil_%d\n", id);

        if (strcmp(name, "readInt") == 0) {
            printf("PUSHS int@0\n");
        } else if (strcmp(name, "readDouble") == 0) {
            printf("PUSHS float@0x0p+0\n");
        } else if (strcmp(name, "readBoolean") == 0) {
            printf("PUSHS bool@false\n");
        } else {
            // readLine should return at EOF???
            printf("PUSHS string@\n");
        }

        printf("LABEL $cg_read_end_%d\n", id);
        return true;
    }

    if (strcmp(name, "ord") == 0) {
        if (node->child_count < 2) {
            printf("PUSHS int@-1\n");
            return true;
        }

        generate_code(node->children[0]);
        generate_code(node->children[1]);
        printf("POPS GF@%%idx_val\n");
        printf("POPS GF@%%str_val\n");
        printf("STRLEN GF@%%str_len GF@%%str_val\n");

        const int id = ord_cnt++;
        printf("LT GF@%%tmp GF@%%idx_val int@0\n");
        printf("JUMPIFEQ $cg_ord_error_%d GF@%%tmp bool@true\n", id);
        printf("LT GF@%%tmp GF@%%idx_val GF@%%str_len\n");
        printf("JUMPIFEQ $cg_ord_valid_%d GF@%%tmp bool@true\n", id);
        printf("JUMP $cg_ord_error_%d\n", id);
        printf("LABEL $cg_ord_valid_%d\n", id);
        printf("STRI2INT GF@%%tmp GF@%%str_val GF@%%idx_val\n");
        printf("PUSHS GF@%%tmp\n");
        printf("JUMP $cg_ord_end_%d\n", id);
        printf("LABEL $cg_ord_error_%d\n", id);
        printf("PUSHS int@-1\n");
        printf("LABEL $cg_ord_end_%d\n", id);
        return true;
    }

    if (strcmp(name, "toStr") == 0) {
        if (node->child_count == 0) {
            printf("PUSHS string@\n");
            return true;
        }

        ASTNode* arg = node->children[0];
        generate_code(arg);

        switch (expression_type(arg)) {
        case TYPE_INT:
            printf("INT2STRS\n");
            break;
        case TYPE_DOUBLE:
            printf("FLOAT2STRS\n");
            break;
        case TYPE_STRING:
            // already the result
            break;
        case TYPE_UNIT:

            printf("POPS GF@%%tmp\n");
            printf("PUSHS string@()\n");
            break;
        case TYPE_BOOL: {
            const int id = to_str_cnt++;
            printf("PUSHS bool@true\n");
            printf("JUMPIFEQS $cg_tostr_true_%d\n", id);
            printf("PUSHS string@false\n");
            printf("JUMP $cg_tostr_end_%d\n", id);
            printf("LABEL $cg_tostr_true_%d\n", id);
            printf("PUSHS string@true\n");
            printf("LABEL $cg_tostr_end_%d\n", id);
            break;
        }
        default:
            // should be known
            break;
        }
        return true;
    }

    if (strcmp(name, "toInt") == 0) {
        if (node->child_count > 0) {
            generate_code(node->children[0]);
            promote_stack_value(node->children[0], TYPE_DOUBLE);
            printf("FLOAT2INTS\n");
        } else {
            printf("PUSHS int@0\n");
        }
        return true;
    }

    if (strcmp(name, "strLength") == 0) {
        if (node->child_count > 0) {
            generate_code(node->children[0]);
            printf("POPS GF@%%tmp_str\n");
            printf("STRLEN GF@%%tmp GF@%%tmp_str\n");
            printf("PUSHS GF@%%tmp\n");
        } else {
            printf("PUSHS int@0\n");
        }
        return true;
    }

    if (strcmp(name, "chr") == 0) {
        if (node->child_count > 0) {
            generate_code(node->children[0]);
            printf("INT2CHARS\n");
        } else {
            printf("PUSHS string@\n");
        }
        return true;
    }

    if (strcmp(name, "subStr") == 0) {
        if (node->child_count < 3) {
            printf("EXIT int@40\n");
            return true;
        }

        generate_code(node->children[0]);
        generate_code(node->children[1]);
        generate_code(node->children[2]);
        printf("POPS GF@%%sub_end\n");
        printf("POPS GF@%%sub_start\n");
        printf("POPS GF@%%sub_val\n");
        printf("STRLEN GF@%%sub_len GF@%%sub_val\n");

        const int id = substr_cnt++;

        // start < 0 or end < 0.
        printf("LT GF@%%tmp GF@%%sub_start int@0\n");
        printf("JUMPIFEQ $cg_sub_error_%d GF@%%tmp bool@true\n", id);
        printf("LT GF@%%tmp GF@%%sub_end int@0\n");
        printf("JUMPIFEQ $cg_sub_error_%d GF@%%tmp bool@true\n", id);

        // start > end
        printf("GT GF@%%tmp GF@%%sub_start GF@%%sub_end\n");
        printf("JUMPIFEQ $cg_sub_error_%d GF@%%tmp bool@true\n", id);

        // start >= length is invalid plus start == length.
        printf("LT GF@%%tmp GF@%%sub_start GF@%%sub_len\n");
        printf("JUMPIFEQ $cg_sub_start_valid_%d GF@%%tmp bool@true\n", id);
        printf("JUMP $cg_sub_error_%d\n", id);
        printf("LABEL $cg_sub_start_valid_%d\n", id);

        // end > length
        printf("GT GF@%%tmp GF@%%sub_end GF@%%sub_len\n");
        printf("JUMPIFEQ $cg_sub_error_%d GF@%%tmp bool@true\n", id);

        printf("MOVE GF@%%sub_res string@\n");
        printf("MOVE GF@%%sub_i GF@%%sub_start\n");
        printf("LABEL $cg_sub_loop_%d\n", id);
        printf("JUMPIFEQ $cg_sub_loop_end_%d GF@%%sub_i GF@%%sub_end\n", id);
        printf("GETCHAR GF@%%char_tmp GF@%%sub_val GF@%%sub_i\n");

        // put the char at idx to the res str
        printf("CONCAT GF@%%sub_res GF@%%sub_res GF@%%char_tmp\n");
        printf("ADD GF@%%sub_i GF@%%sub_i int@1\n");
        printf("JUMP $cg_sub_loop_%d\n", id);
        printf("LABEL $cg_sub_loop_end_%d\n", id);
        printf("PUSHS GF@%%sub_res\n");
        printf("JUMP $cg_sub_end_%d\n", id);

        printf("LABEL $cg_sub_error_%d\n", id);
        printf("EXIT int@40\n"); // error code 40
        printf("LABEL $cg_sub_end_%d\n", id);
        return true;
    }
    if(strcmp(name, "floor") == 0 && node->type == AST_MEMBER) {

        generate_code(node->children[0]);       
        const int id = floor_cnt++;
        printf("POPS GF@%%cg_lhs\n");
        printf("MOVE GF@%%cg_result GF@%%cg_lhs\n");

        //-0
        printf("JUMPIFEQ $cg_floor_end_%d GF@%%cg_lhs float@0x0p+0\n", id); 

        //big number
        printf("LT GF@%%tmp GF@%%cg_lhs float@0x1p+52\n");
        printf("JUMPIFEQ $cg_floor_end_%d GF@%%tmp bool@false\n", id);
        printf("GT GF@%%tmp GF@%%cg_lhs float@-0x1p+52\n");
        printf("JUMPIFEQ $cg_floor_end_%d GF@%%tmp bool@false\n", id);

        //float->int->float
        printf("PUSHS GF@%%cg_lhs\n");
        printf("FLOAT2INTS\n");
        printf("INT2FLOATS\n");
        printf("POPS GF@%%cg_result\n");

        //if neg -> sub 1
        printf("GT GF@%%tmp GF@%%cg_result GF@%%cg_lhs\n");
        printf("JUMPIFEQ $cg_floor_end_%d GF@%%tmp bool@false\n", id);
        printf("SUB GF@%%cg_result GF@%%cg_result float@0x1p+0\n");

        printf("LABEL $cg_floor_end_%d\n", id);
        printf("PUSHS GF@%%cg_result\n");
        return true;
    }

    return false;
}

static void generate_identifier(ASTNode* node)
{
    // not searching by name, parser should resolve the type
    printf("PUSHS LF@v%d\n", node->symbol_id);
}

static void generate_literal(ASTNode* node)
{
    ASTLiteralData* literal = (ASTLiteralData*)node->value;
    if (literal == NULL) {
        return;
    }

    switch (expression_type(node)) {
    case TYPE_INT:
        printf("PUSHS int@%lld\n", literal->value.int_value);
        break;
    case TYPE_DOUBLE:
        printf("PUSHS float@%a\n", literal->value.double_value);
        break;
    case TYPE_STRING:
        printf("PUSHS string@");
        escaped_string(literal->value.string_value);
        putchar('\n');
        break;
    case TYPE_UNIT:
        printf("PUSHS nil@nil\n");
        break;
    case TYPE_BOOL:
        printf("PUSHS bool@%s\n", literal->value.bool_value ? "true" : "false");
        break;
    default:
        break;
    }
}

static void generate_logic(ASTNode* node, ASTOperator op)
{
    const int id = logic_cnt++;
    const char* deciding_value = op == OP_AND ? "false" : "true";

    generate_code(node->children[0]);
    printf("PUSHS bool@%s\n", deciding_value);
    printf("JUMPIFEQS $cg_skip_right_%d\n", id);
    generate_code(node->children[1]);
    printf("JUMP $cg_logic_end_%d\n", id);
    printf("LABEL $cg_skip_right_%d\n", id);
    printf("PUSHS bool@%s\n", deciding_value);
    printf("LABEL $cg_logic_end_%d\n", id);
}

static void generate_binary(ASTNode* node)
{
    if (node->child_count < 2 || node->value == NULL) {
        return;
    }

    const ASTOperator op = *(const ASTOperator*)node->value;
    if (op == OP_AND || op == OP_OR) {
        generate_logic(node, op);
        return;
    }

    generate_code(node->children[0]);
    generate_code(node->children[1]);

    const DataType left_type = expression_type(node->children[0]);
    const DataType right_type = expression_type(node->children[1]);

    if (op == OP_ADD && left_type == TYPE_STRING && right_type == TYPE_STRING) {
        printf("POPS GF@%%cg_rhs\n");
        printf("POPS GF@%%cg_lhs\n");
        printf("CONCAT GF@%%cg_result GF@%%cg_lhs GF@%%cg_rhs\n");
        printf("PUSHS GF@%%cg_result\n");
        return;
    }

    // could be mixed (int/double) need to resolve
    promote_num_pair(left_type, right_type);

    switch (op) {
    case OP_ADD:
        printf("ADDS\n");
        break;
    case OP_SUB:
        printf("SUBS\n");
        break;
    case OP_MUL:
        printf("MULS\n");
        break;
    case OP_DIV:
        if (left_type == TYPE_INT && right_type == TYPE_INT) {
            printf("IDIVS\n");
        } else {
            printf("DIVS\n");
        }
        break;
    case OP_LT:
        printf("LTS\n");
        break;
    case OP_LE:
        printf("GTS\n");
        printf("NOTS\n");
        break;
    case OP_GT:
        printf("GTS\n");
        break;
    case OP_GE:
        printf("LTS\n");
        printf("NOTS\n");
        break;
    case OP_EQ:
        printf("EQS\n");
        break;
    case OP_NE:
        printf("EQS\n");
        printf("NOTS\n");
        break;
    default:
        break;
    }
}

static void generate_unary(ASTNode* node)
{
    if (node->child_count < 1 || node->value == NULL) {
        return;
    }

    generate_code(node->children[0]);

    const ASTOperator op = *(const ASTOperator*)node->value;
    const DataType operand_type = expression_type(node->children[0]);

    if (op == OP_NOT) {
        printf("NOTS\n");
    } else if (op == OP_SUB) {
        if (operand_type == TYPE_DOUBLE) {
            printf("PUSHS float@-0x1p+0\n");
            printf("MULS\n");
        } else {
            // 0-op = NEG
            printf("POPS GF@%%cg_rhs\n");
            printf("PUSHS int@0\n");
            printf("PUSHS GF@%%cg_rhs\n");
            printf("SUBS\n");
        }
    }
}

static void generate_var_decl(ASTNode* node)
{
    ASTVarDeclData* decl = (ASTVarDeclData*)node->value;
    if (decl == NULL || node->symbol_id < 0) {
        return;
    }

    if (node->child_count > 0 && node->children[0] != NULL) {
        ASTNode* initializer = node->children[0];
        generate_code(initializer);

        DataType expected = decl->type;
        if (expected == TYPE_UNKNOWN) {
            expected = expression_type(node);
        }
        promote_stack_value(initializer, expected);
        printf("POPS LF@v%d\n", node->symbol_id);
    }
}

static void generate_assign(ASTNode* node)
{
    if (node->child_count == 0 || node->children[0] == NULL || node->symbol_id < 0)
        return;

    ASTNode* rhs = node->children[0];
    generate_code(rhs);

    const DataType expected = find_symbol_type(curr_func, node->symbol_id);
    promote_stack_value(rhs, expected);
    printf("POPS LF@v%d\n", node->symbol_id);
}

static void generate_block(ASTNode* node)
{

    for (size_t i = 0; i < node->child_count; ++i) {
        generate_statement(node->children[i]);
    }
}

static void generate_if(ASTNode* node)
{
    if (node->child_count < 2)
        return;

    const int id = if_cnt++;
    generate_code(node->children[0]);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $cg_else_%d\n", id);

    generate_statement(node->children[1]);
    printf("JUMP $cg_endif_%d\n", id);

    printf("LABEL $cg_else_%d\n", id);
    if (node->child_count > 2 && node->children[2] != NULL) {
        generate_statement(node->children[2]);
    }
    printf("LABEL $cg_endif_%d\n", id);
}

static void generate_while(ASTNode* node)
{
    if (node->child_count < 2)
        return;

    const int id = while_cnt++;
    printf("LABEL $cg_while_start_%d\n", id);
    generate_code(node->children[0]);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $cg_while_end_%d\n", id);

    generate_statement(node->children[1]);
    printf("JUMP $cg_while_start_%d\n", id);
    printf("LABEL $cg_while_end_%d\n", id);
}

static void generate_return(ASTNode* node)
{
    const DataType return_type = curr_func_ret_type();

    if (node->child_count > 0 && node->children[0] != NULL) {
        ASTNode* value = node->children[0];
        generate_code(value);

        if (return_type == TYPE_UNIT) {

            printf("POPS GF@%%tmp\n");
        } else {
            promote_stack_value(value, return_type);
            printf("POPS LF@%%ret\n");
        }
    }
    //%ret should already hold nil@nil

    if (curr_func_data != NULL && curr_func_data->name != NULL)
        printf("JUMP $cg_epilog_%s\n", curr_func_data->name);
}

static void generate_call(ASTNode* node)
{
    const char* function_name = (const char*)node->value;
    if (function_name == NULL)
        return;

    if (generate_builtin_call(node, function_name))
        return;

    ASTNode* function_ast = find_func_ast(function_name); // get name and ret type of user fnc
    const symbol_t* function_symbol = lookup_func_sym(function_name);

    // left to right reading of args
    for (size_t i = 0; i < node->child_count; ++i) {
        ASTNode* argument = node->children[i];
        generate_code(argument);

        DataType expected_type = TYPE_UNKNOWN;
        if (function_symbol != NULL && function_symbol->param_types != NULL && i < function_symbol->param_count) {
            expected_type = function_symbol->param_types[i];
        } else {
            // fallback when symtable doesnt know
            ASTNode* parameter = function_param_at(function_ast, i);
            if (parameter != NULL) {
                const ASTParamData* param_data = (const ASTParamData*)parameter->value;
                if (param_data != NULL) {
                    expected_type = param_data->type;
                }
            }
        }
        promote_stack_value(argument, expected_type);
    }

    printf("CREATEFRAME\n");
    for (size_t i = 0; i < node->child_count; ++i) {
        printf("DEFVAR TF@%%%zu\n", i);
    }

    // popping in reverse so fist arg in TF@%0
    for (size_t i = node->child_count; i > 0; --i) {
        printf("POPS TF@%%%zu\n", i - 1);
    }

    printf("CALL %s\n", function_name);

    // callees POPFRAME movesframe to TF, read result from TF@%ret; LF@%ret  callers return?

    printf("PUSHS TF@%%ret\n");
}

static void generate_function(ASTNode* node)
{
    ASTFunctionData* function_data = (ASTFunctionData*)node->value;
    if (function_data == NULL || function_data->name == NULL) {
        return;
    }

    ASTNode* previous_function = curr_func;
    ASTFunctionData* previous_function_data = curr_func_data;
    curr_func = node;
    curr_func_data = function_data;

    printf("LABEL %s\n", function_data->name);
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%ret\n");
    printf("MOVE LF@%%ret nil@nil\n");

    emit_function_parameters(node);

    for (size_t i = 0; i < node->child_count; ++i) {
        ASTNode* child = node->children[i];
        if (child != NULL && child->type != AST_PARAM)
            emit_local_defvars(child);
    }

    size_t body_count = 0;
    for (size_t i = 0; i < node->child_count; ++i) {
        if (node->children[i] != NULL && node->children[i]->type != AST_PARAM)
            body_count++;
    }

    if (body_count == 1) {
        for (size_t i = 0; i < node->child_count; ++i) {
            ASTNode* child = node->children[i];
            if (child != NULL && child->type != AST_PARAM) {
                generate_top_level_body(child);
                break;
            }
        }
    } else if (body_count > 1) {
        size_t body_index = 0;
        for (size_t i = 0; i < node->child_count; ++i) {
            ASTNode* child = node->children[i];
            if (child == NULL || child->type == AST_PARAM) {
                continue;
            }
            body_index++;
            generate_top_level_statement(child, body_index == body_count);
        }
    }

    printf("LABEL $cg_epilog_%s\n", function_data->name);
    printf("POPFRAME\n");
    printf("RETURN\n");

    curr_func = previous_function;
    curr_func_data = previous_function_data;
}

static void generate_code(ASTNode* node)
{
    if (node == NULL) {
        return;
    }

    switch (node->type) {
    case AST_PROGRAM:
        for (size_t i = 0; i < node->child_count; ++i) {
            generate_code(node->children[i]);
        }
        break;
    case AST_FUNCTION:
        generate_function(node);
        break;
    case AST_PARAM:
        // in generate_func
        break;
    case AST_BLOCK:
        generate_block(node);
        break;
    case AST_VAR_DECL:
        generate_var_decl(node);
        break;
    case AST_ASSIGN:
        generate_assign(node);
        break;
    case AST_IF:
        generate_if(node);
        break;
    case AST_WHILE:
        generate_while(node);
        break;
    case AST_RETURN:
        generate_return(node);
        break;
    case AST_MEMBER:
        if(strcmp(node->value, "length") == 0)
        {
            generate_builtin_call(node,"strLength");
        }
        else if(strcmp(node->value , "toInt")== 0)
        {
            generate_builtin_call(node,"toInt");
        }
        else if(strcmp(node->value , "toString")== 0)
        {
            generate_builtin_call(node,"toStr");
        }
        else if (strcmp(node->value , "floor")== 0)
        {
            generate_builtin_call(node,"floor");
        }
        break;
        //length → strLength, toInt → toInt, toString → toStr.
    case AST_CALL:
        generate_call(node);
        break;
    case AST_BINARY:
        generate_binary(node);
        break;
    case AST_UNARY:
        generate_unary(node);
        break;
    case AST_LITERAL:
        generate_literal(node);
        break;
    case AST_IDENTIFIER:
        generate_identifier(node);
        break;
    default:

        for (size_t i = 0; i < node->child_count; ++i) {
            generate_code(node->children[i]);
        }
        break;
    }
}

void generate_program(ASTNode* program, const symtable_t* symbols)
{
    if (program == NULL) {
        return;
    }

    gen_program = program;
    gen_symbols = symbols;
    curr_func = NULL;
    curr_func_data = NULL;
    if_cnt = 0;
    while_cnt = 0;
    print_cnt = 0;
    read_cnt = 0;
    ord_cnt = 0;
    substr_cnt = 0;
    logic_cnt = 0;
    to_str_cnt = 0;

    printf(".IFJcode26\n");

    printf("DEFVAR GF@%%tmp\n");
    printf("DEFVAR GF@%%tmp_type\n");
    printf("DEFVAR GF@%%str_val\n");
    printf("DEFVAR GF@%%idx_val\n");
    printf("DEFVAR GF@%%str_len\n");
    printf("DEFVAR GF@%%tmp_str\n");
    printf("DEFVAR GF@%%sub_val\n");
    printf("DEFVAR GF@%%sub_start\n");
    printf("DEFVAR GF@%%sub_end\n");
    printf("DEFVAR GF@%%sub_len\n");
    printf("DEFVAR GF@%%sub_res\n");
    printf("DEFVAR GF@%%sub_i\n");
    printf("DEFVAR GF@%%char_tmp\n");
    printf("DEFVAR GF@%%cg_lhs\n");
    printf("DEFVAR GF@%%cg_rhs\n");
    printf("DEFVAR GF@%%cg_result\n");

    const char* main_function_name = NULL;
    for (size_t i = 0; i < program->child_count; ++i) {
        ASTNode* child = program->children[i];
        if (child == NULL || child->type != AST_FUNCTION) {
            continue;
        }

        ASTFunctionData* data = (ASTFunctionData*)child->value;
        if (data != NULL && data->is_main && data->name != NULL) {
            main_function_name = data->name;
            break;
        }
    }

    if (main_function_name != NULL) {
        printf("CREATEFRAME\n");
        printf("CALL %s\n", main_function_name);
        printf("EXIT int@0\n");
    } else {
        // should be solved by parser
        printf("EXIT int@0\n");
    }

    for (size_t i = 0; i < program->child_count; ++i) {
        if (program->children[i] != NULL && program->children[i]->type == AST_FUNCTION) {
            generate_function(program->children[i]);
        }
    }
}