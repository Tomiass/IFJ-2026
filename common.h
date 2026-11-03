#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

#define INTERNAL_ERROR 99

// malloc, exits with 99 if out of memory
void* safe_malloc(size_t size);

#endif