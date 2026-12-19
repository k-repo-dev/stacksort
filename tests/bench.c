#include "ps_ops.h"
#include "ps_optimize.h"
#include "ps_sort.h"
#include "ps_sort_small.h"
#include "ps_stack.h"
#include "ps_strategies.h"
#include <stdio.h>
#include <stdlib.h>

#define MAX_ROWS 8

typedef struct stats {
    size_t min;
    size_t max;
    size_t total;
    size_t wins;
} stats;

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

static int measure(const ps_state *start, ps_strategy_fn run, size_t *len)
{
    ps_ops ops = {NULL, 0, 0};
    int ok = run(start, &ops) && ps_optimize(start, &ops) && sorts(start, &ops);

    *len = ops.size;
    ps_ops_free(&ops);
    return ok;
}

static void add(stats *st, size_t len)
{
    if (len < st->min)
        st->min = len;
    if (len > st->max)
        st->max = len;
    st->total += len;
}

static void print_row(const char *name, const stats *st, long seeds)
{
    printf("%-10s %6zu %9.1f %6zu %6zu\n", name, st->min,
           (double)st->total / (double)seeds, st->max, st->wins);
}

static int run_seed(size_t n, unsigned int seed, const ps_strategy *table,
                    size_t count, stats *rows, size_t *best)
{
    ps_state *s = random_state(n, seed);
    size_t winner = 0;
    int ok = s != NULL;

    *best = (size_t)-1;
    for (size_t i = 0; ok && i < count; i++) {
        size_t len;

        ok = measure(s, table[i].run, &len);
        add(&rows[i], len);
        if (ok && len < *best) {
            *best = len;
            winner = i;
        }
    }
    if (ok && n <= PS_SMALL_MAX)
        ok = measure(s, ps_sort, best);
    if (ok && n > PS_SMALL_MAX)
        rows[winner].wins++;
    ps_state_destroy(s);
    return ok;
}

int main(int argc, char **argv)
{
    long size;
    long seeds;
    long limit = -1;
    size_t count;
    const ps_strategy *table = ps_strategies(&count);
    stats rows[MAX_ROWS + 1];
    size_t over = 0;

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "usage: %s SIZE SEEDS [LIMIT]\n", argv[0]);
        return 2;
    }
    size = strtol(argv[1], NULL, 10);
    seeds = strtol(argv[2], NULL, 10);
    if (argc == 4)
        limit = strtol(argv[3], NULL, 10);
    if (size < 0 || seeds < 1 || count > MAX_ROWS) {
        fprintf(stderr, "SIZE must be >= 0 and SEEDS >= 1\n");
        return 2;
    }
    for (size_t i = 0; i <= count; i++)
        rows[i] = (stats){(size_t)-1, 0, 0, 0};
    for (long seed = 1; seed <= seeds; seed++) {
        size_t best;

        if (!run_seed((size_t)size, (unsigned int)seed, table, count, rows,
                      &best)) {
            fprintf(stderr, "seed %ld: not sorted or out of memory\n", seed);
            return 1;
        }
        add(&rows[count], best);
        if (limit >= 0 && best > (size_t)limit) {
            fprintf(stderr, "seed %ld: %zu > %ld\n", seed, best, limit);
            over++;
        }
    }
    printf("n %ld, %ld seeds\n%-10s %6s %9s %6s %6s\n", size, seeds, "strategy",
           "min", "average", "max", "wins");
    for (size_t i = 0; i < count; i++)
        print_row(table[i].name, &rows[i], seeds);
    rows[count].wins = (size_t)seeds;
    print_row("push_swap", &rows[count], seeds);
    return over == 0 ? 0 : 1;
}
