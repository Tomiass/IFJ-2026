// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv02

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

#include "common.h"

typedef enum {
    FUNC_BODY_PENDING,
    FUNC_BODY_IN_PROGRESS,
    FUNC_BODY_DONE
} func_body_state_t;

typedef enum {
    SYM_VAR,
    SYM_FUNC
} sym_kind_t;

typedef struct {
    sym_kind_t kind;

    // variable
    DataType type;
    bool is_mutable;

    // function
    DataType return_type;
    bool return_explicit;
    func_body_state_t body_state;
    bool is_builtin;
    size_t list_count;
    const size_t* list_sizes;
    size_t param_count;
    const DataType* param_types;

    // set internaly
    const char* name;
    int unique_id;
} symbol_t;

typedef enum {
    ST_OK,
    ST_REDEFINED // error 4
} st_result_t;

// defined in .c
typedef struct symtable symtable_t;

symtable_t* symtable_init(void);
void symtable_free(symtable_t* st);

void symtable_enter_scope(symtable_t* st);
void symtable_exit_scope(symtable_t* st);

st_result_t symtable_declare(symtable_t* st, const char* name, const symbol_t* new_symbol, symbol_t** out);

symbol_t* symtable_lookup(const symtable_t* st, const char* name);

#endif