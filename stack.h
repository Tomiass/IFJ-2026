// IFJ26 compiler
// authors: Tomáš Teplan xteplat00

#ifndef STACK_H
#define STACK_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int value;
    int type;

} elem_data;

typedef struct s_elem {

    elem_data data;
    struct s_elem* next;

} s_elem;

typedef struct {

    s_elem* top;
    // int size;
} stack;

stack* stack_init(stack* stack);
void stack_dest(stack* stack);
void stack_push(stack* stack, s_elem* elem);
void stack_pop(stack* stack);
elem_data* stack_top(stack* stack);
bool is_stack_empty(stack* stack);

#endif
