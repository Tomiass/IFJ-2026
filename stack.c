// IFJ26 compiler
// authors: Tomáš Teplan xteplat00

#include "stack.h"

// initialize empty stack
stack* stack_init(stack* stack)
{

    stack = malloc(sizeof(stack));
    stack->top = NULL;
    return stack;
}

void stack_dest(stack* stack)
{
    s_elem* curent = stack->top;
    s_elem* tmp;
    while (curent != NULL) {
        tmp = curent;
        curent = curent->next;
        free(tmp);
    }
}

// push element to the stack
void stack_push(stack* stack, s_elem* elem)
{

    elem->next = stack->top;
    stack->top = elem;
}
// pop the top of the stack
void stack_pop(stack* stack)
{
    if (stack->top == NULL)
        return;

    s_elem* tmp = stack->top;
    stack->top = stack->top->next;
    free(tmp);
}
// get the adress of the stack top
elem_data* stack_top(stack* stack)
{
    if (stack->top == NULL) {
        return NULL; //!! gotta check for !!
    }
    return &(stack->top->data);
}
bool is_stack_empty(stack* stack)
{
    if (stack->top == NULL)
        return true;
    return false;
}
