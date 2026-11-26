// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv02

#include "error.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void error_exit(int code, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fprintf(stderr, "error: ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    exit(code);
}