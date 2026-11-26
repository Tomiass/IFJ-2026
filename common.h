// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv02

#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

typedef enum {
    TYPE_UNKNOWN,
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOL,
    TYPE_ANY
} DataType;

// safe allocation alternatives. exit with 99 if out of memory
void* safe_malloc(size_t size);
void* safe_realloc(void* ptr, size_t size);
void* safe_calloc(size_t count, size_t size);

#endif