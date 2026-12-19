#include "ps_op.h"
#include "kit/memory.h"
#include "kit/string.h"

static int swap(ps_stack *s)
{
    int first;
    int second;

    if (s->size < 2)
        return 0;
    first = ps_stack_pop_top(s);
    second = ps_stack_pop_top(s);
    ps_stack_push_top(s, first);
    ps_stack_push_top(s, second);
    return 1;
}

static int push(ps_stack *dst, ps_stack *src)
{
    if (src->size == 0)
        return 0;
    ps_stack_push_top(dst, ps_stack_pop_top(src));
    return 1;
}

static int rotate(ps_stack *s)
{
    if (s->size < 2)
        return 0;
    ps_stack_push_bottom(s, ps_stack_pop_top(s));
    return 1;
}

static int reverse_rotate(ps_stack *s)
{
    if (s->size < 2)
        return 0;
    ps_stack_push_top(s, ps_stack_pop_bottom(s));
    return 1;
}

int ps_apply(ps_state *s, enum ps_op op)
{
    int a_changed;

    switch (op) {
    case PS_OP_SA:
        return swap(&s->a);
    case PS_OP_SB:
        return swap(&s->b);
    case PS_OP_SS:
        a_changed = swap(&s->a);
        return swap(&s->b) | a_changed;
    case PS_OP_PA:
        return push(&s->a, &s->b);
    case PS_OP_PB:
        return push(&s->b, &s->a);
    case PS_OP_RA:
        return rotate(&s->a);
    case PS_OP_RB:
        return rotate(&s->b);
    case PS_OP_RR:
        a_changed = rotate(&s->a);
        return rotate(&s->b) | a_changed;
    case PS_OP_RRA:
        return reverse_rotate(&s->a);
    case PS_OP_RRB:
        return reverse_rotate(&s->b);
    case PS_OP_RRR:
        a_changed = reverse_rotate(&s->a);
        return reverse_rotate(&s->b) | a_changed;
    default:
        return 0;
    }
}

const char *ps_op_name(enum ps_op op)
{
    static const char *const names[PS_OP_COUNT] = {
        "sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr",
    };

    if ((unsigned int)op >= PS_OP_COUNT)
        return NULL;
    return names[op];
}

int ps_op_parse(const char *s, size_t len, enum ps_op *out)
{
    for (int op = 0; op < PS_OP_COUNT; op++) {
        const char *name = ps_op_name((enum ps_op)op);

        if (kit_strlen(name) == len && kit_memcmp(name, s, len) == 0) {
            *out = (enum ps_op)op;
            return 1;
        }
    }
    return 0;
}

enum ps_op ps_op_inverse(enum ps_op op)
{
    switch (op) {
    case PS_OP_PA:
        return PS_OP_PB;
    case PS_OP_PB:
        return PS_OP_PA;
    case PS_OP_RA:
        return PS_OP_RRA;
    case PS_OP_RB:
        return PS_OP_RRB;
    case PS_OP_RR:
        return PS_OP_RRR;
    case PS_OP_RRA:
        return PS_OP_RA;
    case PS_OP_RRB:
        return PS_OP_RB;
    case PS_OP_RRR:
        return PS_OP_RR;
    default:
        return op;
    }
}
