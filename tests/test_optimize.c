#include "ps_op.h"
#include "ps_ops.h"
#include "ps_optimize.h"
#include "ps_stack.h"
#include "ps_test.h"
#include <stdlib.h>
#include <string.h>

#define OPS(...)                                                               \
    (sizeof((enum ps_op[]){__VA_ARGS__}) / sizeof(enum ps_op)), (enum ps_op[]) \
    {                                                                          \
        __VA_ARGS__                                                            \
    }

static unsigned int next_rand(unsigned int *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) & 0x7fff;
}

static ps_state *make_state(size_t na, const int *a, size_t nb, const int *b)
{
    ps_state *s = ps_state_create(na + nb);

    if (s == NULL)
        return NULL;
    for (size_t i = 0; i < na; i++)
        ps_stack_push_bottom(&s->a, a[i]);
    for (size_t i = 0; i < nb; i++)
        ps_stack_push_bottom(&s->b, b[i]);
    return s;
}

static ps_state *copy_state(const ps_state *s)
{
    ps_state *c = ps_state_create(s->a.size + s->b.size);

    if (c == NULL)
        return NULL;
    for (size_t i = 0; i < s->a.size; i++)
        ps_stack_push_bottom(&c->a, ps_stack_at(&s->a, i));
    for (size_t i = 0; i < s->b.size; i++)
        ps_stack_push_bottom(&c->b, ps_stack_at(&s->b, i));
    return c;
}

static int stacks_equal(const ps_stack *x, const ps_stack *y)
{
    if (x->size != y->size)
        return 0;
    for (size_t i = 0; i < x->size; i++) {
        if (ps_stack_at(x, i) != ps_stack_at(y, i))
            return 0;
    }
    return 1;
}

static int states_equal(const ps_state *x, const ps_state *y)
{
    return stacks_equal(&x->a, &y->a) && stacks_equal(&x->b, &y->b);
}

static int copy_ops(ps_ops *dst, size_t n, const enum ps_op *items)
{
    dst->items = NULL;
    dst->size = 0;
    dst->cap = 0;
    for (size_t i = 0; i < n; i++) {
        if (!ps_ops_push(dst, items[i]))
            return 0;
    }
    return 1;
}

static void print_ops(const char *label, size_t n, const enum ps_op *items)
{
    fprintf(stderr, " %s:", label);
    for (size_t i = 0; i < n; i++)
        fprintf(stderr, " %s", ps_op_name(items[i]));
    fprintf(stderr, "\n");
}

static void check_rule(const ps_state *start, size_t n, const enum ps_op *in,
                       size_t m, const enum ps_op *expected)
{
    ps_ops ops;

    if (start == NULL || !copy_ops(&ops, n, in)) {
        ps_test_failures++;
        return;
    }
    CHECK_INT(ps_optimize(start, &ops), 1);
    if (ops.size != m ||
        (m > 0 && memcmp(ops.items, expected, m * sizeof(*expected)) != 0)) {
        fprintf(stderr, "ps_optimize rule mismatch\n");
        print_ops("input", n, in);
        print_ops("expected", m, expected);
        print_ops("got", ops.size, ops.items);
        ps_test_failures++;
    }
    ps_ops_free(&ops);
}

static void check_random(size_t n, unsigned int seed)
{
    unsigned int rng = seed;
    ps_state *start = ps_state_create(n);
    ps_state *want = NULL;
    ps_state *got = NULL;
    ps_ops ops = {NULL, 0, 0};
    ps_ops again = {NULL, 0, 0};
    size_t len = next_rand(&rng) % 60;
    size_t original;

    if (start == NULL)
        goto fail;
    for (size_t i = 0; i < n; i++) {
        if (next_rand(&rng) % 2 == 0)
            ps_stack_push_bottom(&start->a, (int)i);
        else
            ps_stack_push_bottom(&start->b, (int)i);
    }
    for (size_t i = 0; i < len; i++) {
        if (!ps_ops_push(&ops, (enum ps_op)(next_rand(&rng) % PS_OP_COUNT)))
            goto fail;
    }
    want = copy_state(start);
    got = copy_state(start);
    if (want == NULL || got == NULL)
        goto fail;
    for (size_t i = 0; i < ops.size; i++)
        ps_apply(want, ops.items[i]);
    original = ops.size;
    CHECK_INT(ps_optimize(start, &ops), 1);
    CHECK_INT(ops.size <= original, 1);
    for (size_t i = 0; i < ops.size; i++)
        CHECK_INT(ps_apply(got, ops.items[i]), 1);
    if (!states_equal(want, got)) {
        fprintf(stderr, "ps_optimize changed the result: n %zu, seed %u\n", n,
                seed);
        ps_test_failures++;
    }
    if (!copy_ops(&again, ops.size, ops.items))
        goto fail;
    CHECK_INT(ps_optimize(start, &again), 1);
    CHECK_INT(again.size, ops.size);
    goto done;
fail:
    ps_test_failures++;
done:
    ps_ops_free(&again);
    ps_ops_free(&ops);
    ps_state_destroy(got);
    ps_state_destroy(want);
    ps_state_destroy(start);
}

int main(void)
{
    ps_state *full = make_state(3, (int[]){0, 1, 2}, 3, (int[]){3, 4, 5});
    ps_state *b_empty = make_state(3, (int[]){0, 1, 2}, 0, NULL);
    ps_state *tiny = make_state(1, (int[]){0}, 1, (int[]){1});

    // ps_optimize merges
    check_rule(full, OPS(PS_OP_RA, PS_OP_RB), OPS(PS_OP_RR));
    check_rule(full, OPS(PS_OP_RB, PS_OP_RA), OPS(PS_OP_RR));
    check_rule(full, OPS(PS_OP_RRA, PS_OP_RRB), OPS(PS_OP_RRR));
    check_rule(full, OPS(PS_OP_RRB, PS_OP_RRA), OPS(PS_OP_RRR));
    check_rule(full, OPS(PS_OP_SA, PS_OP_SB), OPS(PS_OP_SS));
    check_rule(full, OPS(PS_OP_SB, PS_OP_SA), OPS(PS_OP_SS));

    // ps_optimize cancels
    check_rule(full, OPS(PS_OP_PA, PS_OP_PB), 0, NULL);
    check_rule(full, OPS(PS_OP_PB, PS_OP_PA), 0, NULL);
    check_rule(full, OPS(PS_OP_RA, PS_OP_RRA), 0, NULL);
    check_rule(full, OPS(PS_OP_RRA, PS_OP_RA), 0, NULL);
    check_rule(full, OPS(PS_OP_RB, PS_OP_RRB), 0, NULL);
    check_rule(full, OPS(PS_OP_RRB, PS_OP_RB), 0, NULL);
    check_rule(full, OPS(PS_OP_RR, PS_OP_RRR), 0, NULL);
    check_rule(full, OPS(PS_OP_RRR, PS_OP_RR), 0, NULL);
    check_rule(full, OPS(PS_OP_SA, PS_OP_SA), 0, NULL);
    check_rule(full, OPS(PS_OP_SB, PS_OP_SB), 0, NULL);
    check_rule(full, OPS(PS_OP_SS, PS_OP_SS), 0, NULL);

    // ps_optimize cascades and non-rules
    check_rule(full, OPS(PS_OP_RRR, PS_OP_RA, PS_OP_RB), 0, NULL);
    check_rule(full, OPS(PS_OP_RA, PS_OP_PB, PS_OP_PA, PS_OP_RRA), 0, NULL);
    check_rule(full, OPS(PS_OP_RA, PS_OP_SA, PS_OP_SB, PS_OP_RB),
               OPS(PS_OP_RA, PS_OP_SS, PS_OP_RB));
    check_rule(full, OPS(PS_OP_RA, PS_OP_PB), OPS(PS_OP_RA, PS_OP_PB));
    check_rule(full, OPS(PS_OP_RA, PS_OP_RA, PS_OP_RB),
               OPS(PS_OP_RA, PS_OP_RR));

    // ps_optimize no-ops
    check_rule(b_empty, OPS(PS_OP_PA, PS_OP_PB), OPS(PS_OP_PB));
    check_rule(b_empty, OPS(PS_OP_SB, PS_OP_RB, PS_OP_RRB), 0, NULL);
    check_rule(tiny, OPS(PS_OP_SA, PS_OP_RB, PS_OP_PB), OPS(PS_OP_PB));
    check_rule(tiny, OPS(PS_OP_RR, PS_OP_PA, PS_OP_RR),
               OPS(PS_OP_PA, PS_OP_RR));
    check_rule(full, 0, NULL, 0, NULL);

    // ps_optimize property
    for (size_t n = 0; n <= 8; n++) {
        for (unsigned int seed = 1; seed <= 300; seed++)
            check_random(n, seed);
    }

    ps_state_destroy(full);
    ps_state_destroy(b_empty);
    ps_state_destroy(tiny);
    return TEST_RESULT();
}
