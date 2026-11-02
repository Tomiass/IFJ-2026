#include <stdio.h>
#include <stdlib.h>

#include "common.h"

void* safe_malloc(size_t size)
{
    void* p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "Internal error: out of memory\n");
        exit(INTERNAL_ERROR);
    }
    return p;
}