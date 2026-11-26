// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv02

#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "error.h"

void* safe_malloc(size_t size)
{
    void* p = malloc(size);
    if (p == NULL) {
        error_exit(ERR_INTERNAL, "out of memory");
    }
    return p;
}

void* safe_realloc(void* ptr, size_t size)
{
    void* p = realloc(ptr, size);
    if (p == NULL) {
        error_exit(ERR_INTERNAL, "out of memory");
    }
    return p;
}

void* safe_calloc(size_t count, size_t size)
{
    void* ptr = calloc(count, size);
    if (ptr == NULL) {
        error_exit(ERR_INTERNAL, "out of memory");
    }
    return ptr;
}