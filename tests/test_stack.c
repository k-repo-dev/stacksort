#include "ps_op.h"
#include "ps_stack.h"
#include "ps_test.h"
#include <string.h>

#define MODEL_MAX 10

typedef struct model {
    int a[MODEL_MAX];
    size_t na;
    int b[MODEL_MAX];
    size_t nb;
} model;

static unsigned int next_rand(unsigned int *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) & 0x7fff;
}

static int model_swap(int *s, size_t n)
{
    int tmp;

    if (n < 2)
        return 0;
    tmp = s[0];
    s[0] = s[1];
    s[1] = tmp;
    return 1;
}

static int model_push(int *dst, size_t *ndst, int *src, size_t *nsrc)
{
    if (*nsrc == 0)
        return 0;
    memmove(dst + 1, dst, *ndst * sizeof(int));
    dst[0] = src[0];
    (*ndst)++;
    memmove(src, src + 1, (*nsrc - 1) * sizeof(int));
    (*nsrc)--;
    return 1;
}

static int model_rotate(int *s, size_t n)
{
    int first;

    if (n < 2)
        return 0;
    first = s[0];
    memmove(s, s + 1, (n - 1) * sizeof(int));
    s[n - 1] = first;
    return 1;
}

static int model_reverse_rotate(int *s, size_t n)
{
    int last;

    if (n < 2)
        return 0;
    last = s[n - 1];
    memmove(s + 1, s, (n - 1) * sizeof(int));
    s[0] = last;
    return 1;
}

static int model_apply(model *m, enum ps_op op)
{
    int changed = 0;

    switch (op) {
    case PS_OP_SA:
        return model_swap(m->a, m->na);
    case PS_OP_SB:
        return model_swap(m->b, m->nb);
    case PS_OP_SS:
        changed = model_swap(m->a, m->na);
        return model_swap(m->b, m->nb) | changed;
    case PS_OP_PA:
        return model_push(m->a, &m->na, m->b, &m->nb);
    case PS_OP_PB:
        return model_push(m->b, &m->nb, m->a, &m->na);
    case PS_OP_RA:
        return model_rotate(m->a, m->na);
    case PS_OP_RB:
        return model_rotate(m->b, m->nb);
    case PS_OP_RR:
        changed = model_rotate(m->a, m->na);
        return model_rotate(m->b, m->nb) | changed;
    case PS_OP_RRA:
        return model_reverse_rotate(m->a, m->na);
    case PS_OP_RRB:
        return model_reverse_rotate(m->b, m->nb);
    case PS_OP_RRR:
        changed = model_reverse_rotate(m->a, m->na);
        return model_reverse_rotate(m->b, m->nb) | changed;
    default:
        return 0;
    }
}

static int stack_matches(const ps_stack *s, const int *values, size_t n)
{
    if (s->size != n)
        return 0;
    for (size_t i = 0; i < n; i++) {
        if (ps_stack_at(s, i) != values[i])
            return 0;
    }
    return 1;
}

static int state_matches(const ps_state *s, const model *m)
{
    return stack_matches(&s->a, m->a, m->na) &&
           stack_matches(&s->b, m->b, m->nb);
}

static void check_state(const ps_state *s, const model *m, const char *what,
                        unsigned int seed, size_t step)
{
    if (state_matches(s, m))
        return;
    fprintf(stderr, "ps_apply mismatch: %s, seed %u, step %zu\n", what, seed,
            step);
    ps_test_failures++;
}

static void test_random_case(size_t n, unsigned int seed)
{
    unsigned int rng = seed;
    ps_state *s = ps_state_create(n);
    model m;
    model before;

    if (s == NULL) {
        fprintf(stderr, "ps_state_create(%zu) failed\n", n);
        ps_test_failures++;
        return;
    }
    m.na = next_rand(&rng) % (n + 1);
    m.nb = n - m.na;
    for (size_t i = 0; i < m.na; i++) {
        m.a[i] = (int)(next_rand(&rng) % 21) - 10;
        ps_stack_push_bottom(&s->a, m.a[i]);
    }
    for (size_t i = 0; i < m.nb; i++) {
        m.b[i] = (int)(next_rand(&rng) % 21) - 10;
        ps_stack_push_bottom(&s->b, m.b[i]);
    }
    check_state(s, &m, "initial state", seed, 0);
    for (size_t step = 1; step <= 200; step++) {
        enum ps_op op = (enum ps_op)(next_rand(&rng) % PS_OP_COUNT);
        int changed;

        before = m;
        changed = ps_apply(s, op);
        CHECK_INT(changed, model_apply(&m, op));
        check_state(s, &m, ps_op_name(op), seed, step);
        if (!changed)
            continue;
        ps_apply(s, ps_op_inverse(op));
        check_state(s, &before, "inverse", seed, step);
        ps_apply(s, op);
        check_state(s, &m, "reapply after inverse", seed, step);
    }
    ps_state_destroy(s);
}

static void test_subject_example(void)
{
    static const int start[] = {2, 1, 3, 6, 5, 8};
    static const enum ps_op ops[] = {
        PS_OP_SA,  PS_OP_PB,  PS_OP_PB, PS_OP_PB, PS_OP_RA, PS_OP_RB,
        PS_OP_RRA, PS_OP_RRB, PS_OP_SA, PS_OP_PA, PS_OP_PA, PS_OP_PA,
    };
    static const int sorted[] = {1, 2, 3, 5, 6, 8};
    ps_state *s = ps_state_create(6);

    CHECK_INT(s != NULL, 1);
    if (s == NULL)
        return;
    for (size_t i = 0; i < 6; i++)
        ps_stack_push_bottom(&s->a, start[i]);
    for (size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); i++)
        CHECK_INT(ps_apply(s, ops[i]), 1);
    CHECK_INT(stack_matches(&s->a, sorted, 6), 1);
    CHECK_INT(s->b.size, 0);
    ps_state_destroy(s);
}

static void check_parse(const char *text, int expected_ok,
                        enum ps_op expected_op)
{
    enum ps_op op = PS_OP_COUNT;
    int ok = ps_op_parse(text, strlen(text), &op);

    if (ok == expected_ok && (!ok || op == expected_op))
        return;
    fprintf(stderr, "ps_op_parse mismatch: \"%s\" gave %d\n", text, ok);
    ps_test_failures++;
}

int main(void)
{
    // ps_apply
    test_subject_example();
    for (size_t n = 0; n <= MODEL_MAX; n++) {
        for (unsigned int seed = 1; seed <= 200; seed++)
            test_random_case(n, seed);
    }

    // ps_op_name
    {
        static const char *const names[] = {
            "sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr",
        };

        for (int op = 0; op < PS_OP_COUNT; op++)
            CHECK_INT(strcmp(ps_op_name((enum ps_op)op), names[op]), 0);
    }

    // ps_op_inverse
    CHECK_INT(ps_op_inverse(PS_OP_SA), PS_OP_SA);
    CHECK_INT(ps_op_inverse(PS_OP_SB), PS_OP_SB);
    CHECK_INT(ps_op_inverse(PS_OP_SS), PS_OP_SS);
    CHECK_INT(ps_op_inverse(PS_OP_PA), PS_OP_PB);
    CHECK_INT(ps_op_inverse(PS_OP_PB), PS_OP_PA);
    CHECK_INT(ps_op_inverse(PS_OP_RA), PS_OP_RRA);
    CHECK_INT(ps_op_inverse(PS_OP_RB), PS_OP_RRB);
    CHECK_INT(ps_op_inverse(PS_OP_RR), PS_OP_RRR);
    CHECK_INT(ps_op_inverse(PS_OP_RRA), PS_OP_RA);
    CHECK_INT(ps_op_inverse(PS_OP_RRB), PS_OP_RB);
    CHECK_INT(ps_op_inverse(PS_OP_RRR), PS_OP_RR);

    // ps_op_parse
    for (int op = 0; op < PS_OP_COUNT; op++)
        check_parse(ps_op_name((enum ps_op)op), 1, (enum ps_op)op);
    check_parse("", 0, PS_OP_COUNT);
    check_parse("s", 0, PS_OP_COUNT);
    check_parse("sa ", 0, PS_OP_COUNT);
    check_parse("SA", 0, PS_OP_COUNT);
    check_parse("rrrr", 0, PS_OP_COUNT);
    CHECK_INT(ps_op_parse("rra", 2, &(enum ps_op){PS_OP_COUNT}), 1);

    return TEST_RESULT();
}
