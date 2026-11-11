#include <stdio.h>


typedef enum {

PREC_UNADD,
PREC_UNSUB,
PREC_ADD,
PREC_SUB,
PREC_MUL,
PREC_DIV,
PREC_LT,
PREC_LTE,
PREC_GT,
PREC_GTE,
PREC_NEQ,
PREC_EQT,
PREC_L_BR,
PREC_R,BR,
PREC_ID,
PREC_ET,   //$ end terminal

PREC_SHIFT,    // <
PREC_REDUCE,   // >
PREC_EQUAL,    // =
PREC_ERR  



}PrecSymbols;