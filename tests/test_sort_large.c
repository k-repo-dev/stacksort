#include "ps_op.h"
#include "ps_ops.h"
#include "ps_sort_large.h"
#include "ps_stack.h"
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

static size_t check_case(size_t n, unsigned int seed)
{
    ps_state *s = random_state(n, seed);
    ps_ops ops = {NULL, 0, 0};
    size_t len;

    if (s == NULL) {
        ps_test_failures++;
        return 0;
    }
    CHECK_INT(ps_sort_large(s, &ops), 1);
    for (size_t i = 0; i < ops.size; i++)
        ps_apply(s, ops.items[i]);
    if (!ps_state_is_sorted(s)) {
        fprintf(stderr, "ps_sort_large: n %zu, seed %u not sorted\n", n, seed);
        ps_test_failures++;
    }
    len = ops.size;
    ps_ops_free(&ops);
    ps_state_destroy(s);
    return len;
}

static void check_size(size_t n, unsigned int seeds, size_t limit)
{
    size_t total = 0;
    size_t longest = 0;

    for (unsigned int seed = 1; seed <= seeds; seed++) {
        size_t len = check_case(n, seed);

        total += len;
        if (len > longest)
            longest = len;
        if (limit > 0 && len > limit) {
            fprintf(stderr, "ps_sort_large: n %zu, seed %u: %zu > %zu\n", n,
                    seed, len, limit);
            ps_test_failures++;
        }
    }
    if (getenv("PS_STATS") != NULL)
        fprintf(stderr, "n %zu: %u seeds, average %.1f, max %zu\n", n, seeds,
                (double)total / seeds, longest);
}

static void check_rejects(size_t n, const int *values)
{
    ps_state *s = ps_state_create(n);
    ps_ops ops = {NULL, 0, 0};

    if (s == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < n; i++)
        ps_stack_push_bottom(&s->a, values[i]);
    CHECK_INT(ps_sort_large(s, &ops), 0);
    ps_ops_free(&ops);
    ps_state_destroy(s);
}

int main(void)
{
    // ps_sort_large
    for (size_t n = 6; n <= 20; n++)
        check_size(n, 50, 0);
    check_size(100, 200, 699);
    check_size(500, 50, 5500);
    check_case(0, 1);
    check_case(1, 1);
    check_case(2, 1);
    check_case(2, 2);
    check_rejects(6, (int[]){0, 1, 2, 3, 4, 6});
    check_rejects(6, (int[]){0, 1, -1, 3, 4, 5});

    return TEST_RESULT();
}
