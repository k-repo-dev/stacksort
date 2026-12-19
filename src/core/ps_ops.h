#ifndef PS_OPS_H
#define PS_OPS_H

#include "ps_op.h"
#include <stddef.h>

typedef struct ps_ops {
    enum ps_op *items;
    size_t size;
    size_t cap;
} ps_ops;

int ps_read_ops(int fd, ps_ops *out);
void ps_ops_free(ps_ops *ops);

#endif
