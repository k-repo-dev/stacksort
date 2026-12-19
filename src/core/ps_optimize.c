#include "ps_optimize.h"

static int merge_of(enum ps_op x, enum ps_op y, enum ps_op *out)
{
    if ((x == PS_OP_RA && y == PS_OP_RB) || (x == PS_OP_RB && y == PS_OP_RA))
        *out = PS_OP_RR;
    else if ((x == PS_OP_RRA && y == PS_OP_RRB) ||
             (x == PS_OP_RRB && y == PS_OP_RRA))
        *out = PS_OP_RRR;
    else if ((x == PS_OP_SA && y == PS_OP_SB) ||
             (x == PS_OP_SB && y == PS_OP_SA))
        *out = PS_OP_SS;
    else
        return 0;
    return 1;
}

static int drop_no_ops(const ps_state *start, ps_ops *ops)
{
    ps_state *s = ps_state_create(start->a.size + start->b.size);
    size_t kept = 0;

    if (s == NULL)
        return 0;
    for (size_t i = 0; i < start->a.size; i++)
        ps_stack_push_bottom(&s->a, ps_stack_at(&start->a, i));
    for (size_t i = 0; i < start->b.size; i++)
        ps_stack_push_bottom(&s->b, ps_stack_at(&start->b, i));
    for (size_t i = 0; i < ops->size; i++) {
        if (ps_apply(s, ops->items[i]))
            ops->items[kept++] = ops->items[i];
    }
    ops->size = kept;
    ps_state_destroy(s);
    return 1;
}

static int peephole(ps_ops *ops)
{
    size_t kept = 0;
    int changed = 0;

    for (size_t i = 0; i < ops->size; i++) {
        enum ps_op op = ops->items[i];
        enum ps_op merged;
        int cancelled = 0;

        while (kept > 0) {
            enum ps_op last = ops->items[kept - 1];

            if (op == ps_op_inverse(last)) {
                kept--;
                cancelled = 1;
                break;
            }
            if (!merge_of(last, op, &merged))
                break;
            kept--;
            op = merged;
            changed = 1;
        }
        if (cancelled)
            changed = 1;
        else
            ops->items[kept++] = op;
    }
    ops->size = kept;
    return changed;
}

int ps_optimize(const ps_state *start, ps_ops *ops)
{
    int changed = 1;

    if (!drop_no_ops(start, ops))
        return 0;
    while (changed)
        changed = peephole(ops);
    return 1;
}
