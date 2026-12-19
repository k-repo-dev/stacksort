#include "ps_op.h"
#include "ps_ops.h"
#include "ps_optimize.h"
#include "ps_sort.h"
#include "ps_stack.h"
#include "ps_strategies.h"
#include "ps_test.h"
#include <stdlib.h>

static unsigned int next_rand(unsigned int *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) & 0x7fff;
}

static ps_state *random_state(size_t n, unsigned int seed)
{
    ps_state *s = ps_state_create(n);
    int *perm = malloc((n + 1) * sizeof(*perm));
    unsigned int rng = seed * 7919u;

    if (s == NULL || perm == NULL) {
        ps_state_destroy(s);
        free(perm);
        return NULL;
    }
    for (size_t i = 0; i < n; i++)
        perm[i] = (int)i;
    for (size_t i = n; i > 1; i--) {
        size_t j = (next_rand(&rng) << 15 | next_rand(&rng)) % i;
        int tmp = perm[i - 1];

        perm[i - 1] = perm[j];
        perm[j] = tmp;
    }
    for (size_t i = 0; i < n; i++)
        ps_stack_push_bottom(&s->a, perm[i]);
    free(perm);
    return s;
}

static int sorts(const ps_state *start, const ps_ops *ops)
{
    ps_state *s = ps_state_create(start->a.size);
    int ok;

    if (s == NULL)
        return 0;
    for (size_t i = 0; i < start->a.size; i++)
        ps_stack_push_bottom(&s->a, ps_stack_at(&start->a, i));
    for (size_t i = 0; i < ops->size; i++)
        ps_apply(s, ops->items[i]);
    ok = ps_state_is_sorted(s);
    ps_state_destroy(s);
    return ok;
}

static size_t run_one(const ps_state *s, ps_strategy_fn run, int optimize,
                      const char *name)
{
    ps_ops ops = {NULL, 0, 0};
    size_t len;

    if (!run(s, &ops) || (optimize && !ps_optimize(s, &ops)) ||
        !sorts(s, &ops)) {
        fprintf(stderr, "%s: n %zu failed or did not sort\n", name, s->a.size);
        ps_test_failures++;
    }
    len = ops.size;
    ps_ops_free(&ops);
    return len;
}

static void check_case(size_t n, unsigned int seed, size_t limit)
{
    ps_state *s = random_state(n, seed);
    size_t count;
    const ps_strategy *table = ps_strategies(&count);
    size_t best = (size_t)-1;
    size_t runner;

    if (s == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < count; i++) {
        size_t len;

        run_one(s, table[i].run, 0, table[i].name);
        len = run_one(s, table[i].run, 1, table[i].name);
        if (len < best)
            best = len;
    }
    runner = run_one(s, ps_sort, 0, "ps_sort");
    if (n > 5 && runner != best) {
        fprintf(stderr, "ps_sort: n %zu, seed %u: %zu, best strategy %zu\n", n,
                seed, runner, best);
        ps_test_failures++;
    }
    if (n <= 5)
        CHECK_INT(runner <= best, 1);
    if (limit > 0 && runner > limit) {
        fprintf(stderr, "ps_sort: n %zu, seed %u: %zu > %zu\n", n, seed, runner,
                limit);
        ps_test_failures++;
    }
    ps_state_destroy(s);
}

static void check_rejects(size_t n, const int *values, size_t nb)
{
    ps_state *s = ps_state_create(n + nb);
    size_t count;
    const ps_strategy *table = ps_strategies(&count);

    if (s == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < n; i++)
        ps_stack_push_bottom(&s->a, values[i]);
    for (size_t i = 0; i < nb; i++)
        ps_stack_push_bottom(&s->b, (int)(n + i));
    for (size_t i = 0; i < count; i++) {
        ps_ops ops = {NULL, 0, 0};

        CHECK_INT(table[i].run(s, &ops), 0);
        ps_ops_free(&ops);
    }
    ps_state_destroy(s);
}

int main(void)
{
    size_t count;
    const ps_strategy *table = ps_strategies(&count);

    // ps_strategies
    CHECK_INT(count, 3);
    for (size_t i = 0; i < count; i++)
        CHECK_INT(table[i].name != NULL && table[i].run != NULL, 1);

    // strategies and runner
    for (size_t n = 0; n <= 20; n++) {
        for (unsigned int seed = 1; seed <= 20; seed++)
            check_case(n, seed, 0);
    }
    for (unsigned int seed = 1; seed <= 20; seed++)
        check_case(100, seed, 699);
    for (unsigned int seed = 1; seed <= 5; seed++)
        check_case(500, seed, 5500);
    check_rejects(6, (int[]){0, 1, 2, 3, 4, 6}, 0);
    check_rejects(6, (int[]){0, 1, -1, 3, 4, 5}, 0);
    check_rejects(5, (int[]){0, 1, 2, 3, 4}, 1);

    return TEST_RESULT();
}
