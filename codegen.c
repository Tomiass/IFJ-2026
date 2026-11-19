#include "codegen.h"


//helper function for string handling
void escaped_string(const char* str){

    if(str == NULL) return;

    for(int i=0; str[i] != '\0';i++){

        unsigned char c = (unsigned char)str[i];
        if(c <=32 || c == 35 || c == 92){
            printf("\\%03d",c);
        }else{
            putchar(c);
        }
    }

}

void generate_builtin_functions(ASTNode* node,symtable_t* st,const char* func_name){

    if(strcmp(func_name,"print") == 0){

        generate_code(node->children[0],st);    //argument to the stack
        printf("POPS GF@%%tmp\n");

        //when has to print Unit
        static int print_cnt = 0;
        int id = print_cnt++;
        printf("TYPE GF@%%tmp_type GF@%%tmp\n");
        printf("PUSHS GF@%%tmp_type\n");
        printf("PUSHS string@nil\n");
        printf("JUMPIFEQS $print_nil_%d\n",id);
        //actually has to write smth
        printf("WRITE GF@%%tmp\n");
        printf("JUMP $print_end_%d\n",id);


        //writing label
        printf("LABEL $print_nil_%d\n",id);
        printf("WRITE string@()\n");

        printf("LABEL $print_end_%d\n",id);
        return;
    }

    if(strcmp(func_name,"readInt") == 0 ||strcmp(func_name,"readDouble") == 0 || strcmp(func_name,"readLine") == 0){

        const char* type_str = "int";
        if(strcmp(func_name, "readDouble") ==0) type_str = "float";
        if(strcmp(func_name, "readLine") ==0) type_str = "string";
        
        static int read_cnt = 0;
        int id = read_cnt++;
        printf("READ GF@%%tmp %s\n",type_str);

        //is read nil?
        printf("TYPE GF@%%tmp_type GF@%%tmp\n");
        printf("PUSHS GF@%%tmp_type\n");
        printf("PUSHS string@nil\n");
        printf("JUMPIFEQS $read_nil_%d\n", id);

        //not nil then stack
        printf("PUSHS GF@%%tmp\n");
        printf("JUMP $read_end_%d\n",id);

        //push zeroes
        printf("LABEL $read_nil_%d\n",id);
        if(strcmp(func_name, "readInt") ==0) printf("PUSHS int@0\n");
        else if(strcmp(func_name, "readDouble") ==0) printf("PUSHS float@0x0p+0\n"); 
        else printf("PUSHS string@\n");

        printf("LABEL $read_end_%d\n",id);
        return;
    }
    // ord(value: String, index: Int): Int
    if(strcmp(func_name,"ord") ==0){
        generate_code(node->children[0],st);
        printf("POPS GF@%%str_val\n");
        generate_code(node->children[1],st);
        printf("POPS GF@%%idx_val\n");


        static int ord_cnt = 0;
        int id = ord_cnt++;

        printf("STRLEN GF@%%str_len GF@%%str_val\n");
        //idx < 0? then -1
        printf("PUSHS GF@%%idx_val\n");
        printf("PUSHS int@0\n");
        printf("LTS\n"); 
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $ord_error_%d\n",id);


        //index >= len? then -1
        printf("PUSHS GF@%%idx_val\n");
        printf("PUSHS GF@%%str_len\n");
        printf("LTS\n");
        printf("PUSHS bool@false\n");
        printf("JUMPIFEQS $ord_error_%d\n",id);

        printf("STRI2INT GF@%%tmp GF@%%str_val GF@%%idx_val\n");
        printf("PUSHS GF@%%tmp\n");
        printf("JUMP $ord_end_%d\n",id);

        printf("LABEL $ord_error_%d\n",id);
        printf("PUSHS int@-1\n");

        printf("LABEL $ord_end_%d\n",id);
        return;
    }


    if(strcmp(func_name, "toStr") == 0){
        generate_code(node->children[0],st);

        data_type_t arg_type = get_node_type(st,node->children[0]);
        if(arg_type == TYPE_INT) printf("INT2STRS\n");
        else printf("FLOAT2STRS\n");
        return;
        
    }

    if(strcmp(func_name,"toInt") == 0){

        generate_code(node->children[0],st);
        printf("FLOAT2INTS\n");
        return;
    }

    if(strcmp(func_name,"strLength")==0){

        generate_code(node->children[0],st);
        printf("POPS GF@%%tmp_str\n");
        printf("STRLEN GF@%%tmp GF@%%tmp_str\n");
        printf("PUSHS GF@%%tmp\n");
        return;

    }

    if(strcmp(func_name,"chr") ==0){

        generate_code(node->children[0],st);
        printf("INT2CHARS\n");
        return;
    }
    //subStr(value: String, start: Int, end: Int): String
    if(strcmp(func_name,"subStr") == 0){

        generate_code(node->children[0],st); //value
        printf("POPS GF@%%sub_val\n");
        generate_code(node->children[1],st);     //start
        printf("POPS GF@%%sub_start\n");        
        generate_code(node->children[2],st);   //end
        printf("POPS GF@%%sub_end\n");
        
        static int sub_cnt =0;
        int id = sub_cnt++;

        //get the substring length
        printf("STRLEN GF@%%sub_len GF@%%sub_val\n");

        // start <0 or end <0
        printf("PUSHS GF@%%sub_start\n");
        printf("PUSHS int@0\n");
        printf("LTS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $sub_err_%d\n",id);

        printf("PUSHS GF@%%sub_end\n");
        printf("PUSHS int@0\n");
        printf("LTS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $sub_err_%d\n",id);


        //start > end

        printf("PUSHS GF@%%sub_start\n");
        printf("PUSHS GF@%%sub_end\n");
        printf("GTS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $sub_err_%d\n",id);

        //start >= strLength

        printf("PUSHS GF@%%sub_start\n");
        printf("PUSHS GF@%%sub_len\n");
        printf("GTS\n"); 
        printf("PUSHS bool@false\n");
        printf("JUMPIFEQS $sub_err_%d\n",id);

        //end > strLength

        printf("PUSHS GF@%%sub_end\n");
        printf("PUSHS GF@%%sub_len\n");
        printf("GTS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $sub_err_%d\n",id);


        //for(int i = start;i==end;i++) loop
        printf("MOVE GF@%%sub_res string@\n");   
        //i==end
        printf("MOVE GF@%%sub_i GF@%%sub_start\n");

        printf("LABEL $sub_loop_start_%d\n",id);

        //i==end
        printf("PUSHS GF@%%sub_i\n");
        printf("PUSHS GF@%%sub_end\n");
        printf("EQS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $sub_loop_end_%d\n",id);

        //get char at idx
        printf("GETCHAR GF@%%char_tmp GF@%%sub_val GF@%%sub_i\n");

        //concat to result str
        printf("CONCAT GF@%%sub_res GF@%%sub_val GF@%%char_tmp\n");

        //increment i
        printf("PUSHS GF@%%sub_i\n");
        printf("PUSHS int@1\n");
        printf("ADDS\n");
        printf("POPS GF@%%sub_i\n");
        //next iterration
        printf("JUMP $sub_loop_start_%d\n",id);

        printf("LABEL $sub_loop_end_%d\n",id);

        //return sub_res
        printf("PUSHS GF@%%sub_res\n");
        printf("JUMP $sub_end_%d\n",id);


        printf("LABEL $sub_err_%d\n",id);
        printf("EXIT int@40\n");  //err code 40

        printf("LABEL $sub_end_%d\n",id);
        return;




    }



}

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

void generate_identifier(ASTNode* node, symtable_t* st){

    char* var = (char*)node->value;
    symbol_t* sym = symtable_lookup(st,var);
    if(sym != NULL) printf("PUSHS LF@%s$%d\n",sym->name,sym->unique_id);
    else printf("PUSHS LF@%s\n",var);
}

void generate_block(ASTNode* node,symtable_t* st){

    symtable_enter_scope(st);                     //scope differenciating
    for(int i=0;i<node->child_count;i++){
        generate_code(node->children[i],st);

    }
    symtable_exit_scope(st);

}

void generate_call(ASTNode* node,symtable_t* st){

    char* func_name = (char*)node->value;
    if(func_name == NULL) return;

    if (strcmp(func_name, "print") == 0 ||
        strcmp(func_name, "readInt") == 0 ||
        strcmp(func_name, "readDouble") == 0 ||
        strcmp(func_name, "readLine") == 0 ||
        strcmp(func_name, "ord") == 0 ||
        strcmp(func_name, "toStr") == 0 ||
        strcmp(func_name, "toInt") == 0 ||
        strcmp(func_name, "strLength") == 0 ||
        strcmp(func_name, "chr") == 0 ||
        strcmp(func_name, "subStr") == 0){

            generate_builtin_functions(node,st,func_name);
            return;
    }

    printf("CREATEFRAME\n");

    //args to TF and to the stack
    for(size_t i = 0;i<node->child_count;i++){

        generate_code(node->children[i],st);
        printf("DEFVAR TF@%%%zu\n",i);
        printf("POPS TF@%%%zu\n",i);  
    }

    printf("CALL %s\n",func_name);

    //get return type
    symbol_t* func_sym = symtable_lookup(st,func_name);
    if(func_sym != NULL && func_sym->type != TYPE_UNIT) printf("PUSHS LF@%%ret\n"); 


}

static int if_cnt = 0;
void generate_if(ASTNode* node, symtable_t* st){

    int id = if_cnt++;

    generate_code(node->children[0],st);
    //when false on stack, jmp to else
    printf("PUSHS bool@false\n");      
    printf("JUMPIFEQS $else_%d\n",id);        

    //then block 
    generate_code(node->children[1],st);
    printf("JUMP $endif%d\n",id);

    //else label
    printf("LABEL $else_%d\n",id);
    //else block
    if(node->child_count >2 && node->children[2] != NULL){
        generate_code(node->children[2],st);


    }
    printf("LABEL $endif%d\n",id);

}  

static int while_cnt = 0;
void generate_while(ASTNode* node,symtable_t* st){

    int id = while_cnt ++;

    printf("LABEL $while_start%d\n",id);

    generate_code(node->children[0],st);

    //if false
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $while_end%d\n",id);

    //then 
    generate_code(node->children[1],st);
    

    //next iterration
    printf("JUMP $while_start%d\n",id);

    //end of while
    printf("LABEL $while_end%d\n",id);

}    

static const char* curr_func_name  = NULL;
void generate_return(ASTNode* node,symtable_t* st){

    if(node->child_count >0 && node->children[0] != NULL){

        generate_code(node->children[0],st);

        printf("POPS LF@%%ret\n");
    }else{
        printf("MOVE LF@%%ret nil@nil\n");            //empty return (unit)
    }

    if(curr_func_name != NULL){
        printf("JUMP $%s$epilog\n",curr_func_name);
    }


}
void generate_function(ASTNode* node,symtable_t* st){

    ASTFunctionData* func_data = (ASTFunctionData*)node->value;   //get fnc data from struct

    if(func_data == NULL || func_data->name == NULL) return;

    curr_func_name = func_data->name;

    printf("LABEL %s\n",curr_func_name);
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%ret\n");
    printf("MOVE LF@%%ret nil@nil\n");
    //iterrates through children (paramns,blocks)
    for(int i=0; i<node->child_count;i++){
        generate_code(node->children[i],st);

    }

    printf("MOVE LF@%%ret\n");
    printf("LABEL $%s$epilog\n",curr_func_name);
    printf("POPFRAME\n");
    printf("RETURN\n");

    curr_func_name = NULL;



}
void generate_program(ASTNode* node, symtable_t* st){

    printf(".IFJcode26\n");
    printf("DEFVAR GF@%%tmp\n");
    printf("DEFVAR GF@%%sub_val\n");
    printf("DEFVAR GF@%%sub_start\n");
    printf("DEFVAR GF@%%sub_end\n");
    printf("DEFVAR GF@%%sub_len\n");
    printf("DEFVAR GF@%%sub_res\n");
    printf("DEFVAR GF@%%sub_i\n");
    printf("DEFVAR GF@%%char_tmp\n");
    printf("DEFVAR GF@%%tmp_type\n");

    const char* main_fnc_name = NULL;
    for(size_t i=0;i<node->child_count;i++){                      //get all the func in program
        if(node->children[i]->type == AST_FUNCTION){

            ASTFunctionData* func_data = (ASTFunctionData*)node->children[i]->value;
            if(func_data != NULL && func_data->is_main){
                main_fnc_name = func_data->name;
                break;
            }
        }

    }

    if(main_fnc_name != NULL){
        printf("CREATEFRAME\n");
        printf("CALL %s\n",main_fnc_name);
        printf("EXIT int@0\n");
    }
    //generates definitions for other func
    for(size_t i=0;i<node->child_count;i++){
        generate_code(node->children[i],st);

    }

}

void generate_var_decl(ASTNode* node, symtable_t* st){

ASTVarDeclData* var_data = (ASTVarDeclData*)node->value;

if(var_data == NULL || var_data->name == NULL) return;   //error

printf("DEFVAR LF@%s\n", var_data->name);

if(node->child_count >0 && node->children[0] != NULL){
    generate_code(node->children[0],st); 
    printf("POPS LF@%s\n",var_data->name);
}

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

            if(t1 == TYPE_DOUBLE || t2 == TYPE_DOUBLE) printf("DIVS\n");
            else printf("IDIVS\n"); break;
        default: break;


    }
    
    
    
}

void generate_literal(ASTNode* node){

    ASTLiteralData* lit = (ASTLiteralData*)node->value;
    if(lit->type == TYPE_INT) printf("PUSHS int@%d\n",lit->value.int_value);
    else if(lit->type == TYPE_DOUBLE) printf("PUSHS float@%a\n",lit->value.double_value);
    else if(lit->type == TYPE_STRING){                                       //viz 7.3 in specifiaction
     printf("PUSHS string@");
        escaped_string(lit->value.string_value);
    printf("\n");
    }
}

void generate_assign(ASTNode* node, symtable_t* st){

    if(node->child_count >0 && node->children[0] != NULL){

        generate_code(node->children[0],st);

    }

    char* var = (char*)node->value;
    if(var != NULL) printf("POPS LF@%s\n",var);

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
        generate_identifier(node,st);  
        break;

        case AST_ASSIGN:
        generate_assign(node,st);
        break;

        case AST_VAR_DECL:
        generate_var_decl(node,st);
        break;

        case AST_BLOCK:
        generate_block(node,st);
        break;

        case AST_IF:
        generate_if(node,st);
        break;

        case AST_WHILE:
        generate_while(node,st);
        break;

        case AST_RETURN:
        generate_return(node,st);
        break;
        
        case AST_FUNCTION:
        generate_function(node,st);
        break;

        case AST_CALL:
        generate_call(node,st);
        break;

        default:
            for(size_t i =0; i<node->child_count;i++){          //for everyhing requiering more than 2 children
                generate_code(node->children[i],st);

            }
    }
    
}