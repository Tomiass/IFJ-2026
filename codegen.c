#include "codegen.h"



//need to get data type for idiv of identifier
data_type_t get_node_type(const symtable_t* st, ASTNode* node){

    if(node == NULL) return TYPE_UNKNOWN;

    if(node->type == AST_LITERAL){
        ASTLiteralData *lit = (ASTLiteralData*)node->value;
        return lit->type; 

    }
    if(node->type == AST_IDENTIFIER){
        char* var_name = (char*)node->value;
        symbol_t* sym = symtable_lookup(st,var_name);
        if(sym != NULL) return sym->type;
        return TYPE_UNKNOWN;

    }
    return TYPE_UNKNOWN;
}

void generate_identifier(ASTNode* node){

    char* var = (char*)node->value;
    printf("PUSHS LF@%s",var);
}

void generate_binary(ASTNode* node,symtable_t* st){
    
    generate_code(node->children[0],st);      //pushes 1st val to stack
    generate_code(node->children[1],st);

    ASTOperator op = (ASTOperator)(intptr_t)node->value;
    
    switch(op){

        case OP_ADD: printf("ADDS\n"); break;
        
        case OP_EQ:  printf("EQS\n"); break;
        case OP_GT:  printf("GTS\n"); break;
        case OP_LT:  printf("LTS\n"); break;
        case OP_MUL: printf("MULS\n"); break;
        case OP_SUB: printf("SUBS\n"); break;

        case OP_GE:
            printf("LTS\n");
            printf("NOTS\n");
            break;
        case OP_LE:
            printf("GTS\n");
            printf("NOTS\n");
            break; 
        case OP_NE:  
            printf("EQS\n");
            printf("NOTS\n");
            break;

        case OP_DIV:
            data_type_t t1 = get_node_type(st,node->children[0]);
            data_type_t t2 = get_node_type(st,node->children[1]);

            if(t1 == TYPE_DOUBLE || t2 == TYPE_DOUBLE) printf("IDIVS\n");
            else printf("DIVS\n"); break;
        default: break;


    }
    
    
    
}

void generate_literal(ASTNode* node){

    ASTLiteralData* lit = (ASTLiteralData*)node->value;
    if(lit->type == TYPE_INT) printf("PUSHS int@%d\n",lit->value.int_value);
    else if(lit->type == TYPE_DOUBLE) printf("PUSHS float@%a\n",lit->value.double_value);
    else if(lit->type == TYPE_STRING) printf("PUSHS string@%s\n",lit->value.string_value);


}
    //dispatcher
void generate_code(ASTNode* node,symtable_t* st){

    if(node == NULL) return;

    switch(node->type){

        case AST_BINARY:
        generate_binary(node,st);
        break;

        case AST_LITERAL:
        generate_literal(node);
        break;

        case AST_IDENTIFIER:
        generate_identifier(node);  //to be continued
        break;

        default:
            for(size_t i =0; i<node->child_count;i++){          //for everyhing requiering more than 2 children
                generate_code(node->children[i],st);

            }
    }
    
}