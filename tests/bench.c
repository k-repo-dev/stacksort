#include "ps_ops.h"
#include "ps_sort.h"
#include "ps_stack.h"
#include <stdio.h>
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

static int sort_one(size_t n, unsigned int seed, size_t *len)
{
    ps_state *s = random_state(n, seed);
    ps_ops ops = {NULL, 0, 0};
    int ok;

    if (s == NULL || !ps_sort(s, &ops)) {
        ps_ops_free(&ops);
        ps_state_destroy(s);
        return 0;
    }
    for (size_t i = 0; i < ops.size; i++)
        ps_apply(s, ops.items[i]);
    ok = ps_state_is_sorted(s);
    *len = ops.size;
    ps_ops_free(&ops);
    ps_state_destroy(s);
    return ok;
}

int main(int argc, char **argv)
{
    long size;
    long seeds;
    long limit = -1;
    size_t min = (size_t)-1;
    size_t max = 0;
    size_t total = 0;
    size_t over = 0;

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "usage: %s SIZE SEEDS [LIMIT]\n", argv[0]);
        return 2;
    }
    size = strtol(argv[1], NULL, 10);
    seeds = strtol(argv[2], NULL, 10);
    if (argc == 4)
        limit = strtol(argv[3], NULL, 10);
    if (size < 0 || seeds < 1) {
        fprintf(stderr, "SIZE must be >= 0 and SEEDS >= 1\n");
        return 2;
    }
    for (long seed = 1; seed <= seeds; seed++) {
        size_t len = 0;

        if (!sort_one((size_t)size, (unsigned int)seed, &len)) {
            fprintf(stderr, "seed %ld: not sorted or out of memory\n", seed);
            return 1;
        }
        if (len < min)
            min = len;
        if (len > max)
            max = len;
        total += len;
        if (limit >= 0 && len > (size_t)limit) {
            fprintf(stderr, "seed %ld: %zu > %ld\n", seed, len, limit);
            over++;
        }
    }
    printf("n %ld, %ld seeds: min %zu, average %.1f, max %zu\n", size, seeds,
           min, (double)total / (double)seeds, max);
    return over == 0 ? 0 : 1;
}
