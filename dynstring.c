// author: Tomáš Teplan
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dynstring.h"
#include "common.h"

void append_char_to_string(char** string, char c)
{
    size_t length = strlen(*string);
    *string = safe_realloc(*string, length + 2);
    (*string)[length] = c;
    (*string)[length + 1] = '\0';
}
