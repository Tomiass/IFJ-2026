// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv00

#ifndef ERROR_H
#define ERROR_H

enum {
    ERR_LEXICAL = 1,
    ERR_SYNTAX = 2,
    ERR_UNDEFINED = 3,
    ERR_REDEFINITION = 4,
    ERR_ARGS = 5,
    ERR_TYPE = 6,
    ERR_IMMUTABLE = 7,
    ERR_OTHER_SEMANTIC = 10,
    ERR_INTERNAL = 99,
};

void error_exit(int code, const char* fmt, ...);

#endif