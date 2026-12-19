#ifndef PS_STRATEGIES_H
#define PS_STRATEGIES_H

#include "ps_ops.h"
#include "ps_stack.h"
#include <stddef.h>

typedef int (*ps_strategy_fn)(const ps_state *start, ps_ops *out);

typedef struct ps_strategy {
    const char *name;
    ps_strategy_fn run;
} ps_strategy;

const ps_strategy *ps_strategies(size_t *count);
int ps_strategy_radix(const ps_state *start, ps_ops *out);
int ps_strategy_chunks(const ps_state *start, ps_ops *out);

#endif
