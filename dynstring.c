// author: Tomáš Teplan
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void dyn_string(char** string, char c)
{

    size_t length = strlen(*string);
    char* temp = realloc(*string, length + 2);
    if (temp == NULL) {
        free(*string);
        exit(1);
    }

    *string = temp;
    (*string)[length] = c;
    (*string)[length + 1] = '\0';
}
