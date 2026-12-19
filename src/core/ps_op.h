#ifndef PS_OP_H
#define PS_OP_H

#include "ps_stack.h"
#include <stddef.h>

enum ps_op {
    PS_OP_SA,
    PS_OP_SB,
    PS_OP_SS,
    PS_OP_PA,
    PS_OP_PB,
    PS_OP_RA,
    PS_OP_RB,
    PS_OP_RR,
    PS_OP_RRA,
    PS_OP_RRB,
    PS_OP_RRR,
    PS_OP_COUNT
};

int ps_apply(ps_state *s, enum ps_op op);
const char *ps_op_name(enum ps_op op);
int ps_op_parse(const char *s, size_t len, enum ps_op *out);
enum ps_op ps_op_inverse(enum ps_op op);

#endif
