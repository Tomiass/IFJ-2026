// IFJ26 compiler
// authors: Vladyslav Bandurka xbanduv02

#include <stdlib.h>
#include <string.h>

#include "bst.h"
#include "common.h"
#include "symtable.h"

typedef struct scope {
    BST* symbols;
    struct scope* parent;
} scope_t;

struct symtable {
    scope_t* top;
    scope_t* global;
    int last_id;
};

static void symbol_free(void* ptr)
{
    symbol_t* s = ptr;
    if (!s)
        return;
    free((void*)s->name);
    free((void*)s->param_types);
    free((void*)s->list_sizes);
    free(s);
}

static symbol_t* symbol_make(const symbol_t* new_symbol, const char* name, int id)
{
    symbol_t* s = safe_malloc(sizeof *s);

    *s = *new_symbol;
    s->unique_id = id;

    size_t name_bytes = strlen(name) + 1;
    char* name_copy = safe_malloc(name_bytes);
    memcpy(name_copy, name, name_bytes);
    s->name = name_copy;

    s->param_types = NULL;
    if (new_symbol->param_count > 0) {
        size_t bytes = new_symbol->param_count * sizeof(DataType);
        DataType* types = safe_malloc(bytes);
        memcpy(types, new_symbol->param_types, bytes);
        s->param_types = types;
    }

    s->list_sizes = NULL;
    if (new_symbol->list_count > 0) {
        size_t bytes = new_symbol->list_count * sizeof(size_t);
        size_t* sizes = safe_malloc(bytes);
        memcpy(sizes, new_symbol->list_sizes, bytes);
        s->list_sizes = sizes;
    }

    return s;
}

static void scope_push(symtable_t* st)
{
    scope_t* sc = safe_malloc(sizeof *sc);
    sc->symbols = bst_init();
    sc->parent = st->top;
    st->top = sc;
    if (!st->global)
        st->global = sc;
}

static void scope_pop(symtable_t* st)
{
    scope_t* sc = st->top;
    if (!sc)
        return;
    st->top = sc->parent;
    if (st->global == sc)
        st->global = NULL;
    bst_destroy(sc->symbols, symbol_free);
    free(sc);
}

void symtable_enter_scope(symtable_t* st)
{
    scope_push(st);
}

void symtable_exit_scope(symtable_t* st)
{
    if (st->top == st->global)
        return;
    scope_pop(st);
}

st_result_t symtable_declare(symtable_t* st, const char* name, const symbol_t* new_symbol, symbol_t** out)
{
    if (bst_search(st->top->symbols, name))
        return ST_REDEFINED;

    symbol_t* sym = symbol_make(new_symbol, name, st->last_id + 1);
    bst_insert(st->top->symbols, name, sym);

    st->last_id++;
    if (out)
        *out = sym;
    return ST_OK;
}

symbol_t* symtable_lookup(const symtable_t* st, const char* name)
{
    for (const scope_t* sc = st->top; sc; sc = sc->parent) {
        symbol_t* sym = bst_search(sc->symbols, name);
        if (sym != NULL)
            return sym;
    }
    return NULL;
}

typedef struct {
    const char* name;
    DataType return_type;
    size_t param_count;
    DataType param_types[3];
} builtin_t;

static const builtin_t BUILTINS[] = {
    { "print", TYPE_UNIT, 1, { TYPE_ANY } },
    { "readLine", TYPE_STRING, 0, { 0 } },
    { "readInt", TYPE_INT, 0, { 0 } },
    { "readDouble", TYPE_DOUBLE, 0, { 0 } },
    { "readBoolean", TYPE_BOOL, 0, { 0 } },
    { "toStr", TYPE_STRING, 1, { TYPE_ANY } },
    { "toInt", TYPE_INT, 1, { TYPE_DOUBLE } },
    { "strLength", TYPE_INT, 1, { TYPE_STRING } },
    { "subStr", TYPE_STRING, 3, { TYPE_STRING, TYPE_INT, TYPE_INT } },
    { "ord", TYPE_INT, 2, { TYPE_STRING, TYPE_INT } },
    { "chr", TYPE_STRING, 1, { TYPE_INT } },
};

static void register_builtins(symtable_t* st)
{
    for (size_t i = 0; i < sizeof BUILTINS / sizeof BUILTINS[0]; i++) {
        const builtin_t* b = &BUILTINS[i];

        symbol_t new_symbol = { 0 };
        new_symbol.kind = SYM_FUNC;
        new_symbol.return_type = b->return_type;
        new_symbol.return_explicit = true;
        new_symbol.body_state = FUNC_BODY_DONE;
        new_symbol.is_builtin = true;
        new_symbol.param_count = b->param_count;
        new_symbol.param_types = b->param_types;
        new_symbol.list_count = 1;
        new_symbol.list_sizes = &b->param_count;

        symtable_declare(st, b->name, &new_symbol, NULL);
    }
}

symtable_t* symtable_init(void)
{
    symtable_t* st = safe_malloc(sizeof *st);
    st->top = NULL;
    st->global = NULL;
    st->last_id = 0;

    scope_push(st);
    register_builtins(st);
    return st;
}

void symtable_free(symtable_t* st)
{
    if (!st)
        return;
    while (st->top)
        scope_pop(st);
    free(st);
}