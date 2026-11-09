#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

// safe allocation alternatives. exit with 99 if out of memory
void* safe_malloc(size_t size);
void* safe_realloc(void* ptr, size_t size);

#endif