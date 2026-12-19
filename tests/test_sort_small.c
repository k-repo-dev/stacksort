#include "ps_op.h"
#include "ps_ops.h"
#include "ps_sort_small.h"
#include "ps_stack.h"
#include "ps_test.h"
#include <stdlib.h>
#include <string.h>

#define MAX_N 5
#define MAX_STATES 720

typedef struct model {
    int a[MAX_N];
    int na;
    int b[MAX_N];
    int nb;
} model;

typedef struct graph {
    model states[MAX_STATES];
    int dist[MAX_STATES];
    int count;
} graph;

static int model_swap(int *s, int n)
{
    int tmp;

    if (n < 2)
        return 0;
    tmp = s[0];
    s[0] = s[1];
    s[1] = tmp;
    return 1;
}

static int model_push(int *dst, int *ndst, int *src, int *nsrc)
{
    if (*nsrc == 0)
        return 0;
    for (int i = *ndst; i > 0; i--)
        dst[i] = dst[i - 1];
    dst[0] = src[0];
    (*ndst)++;
    for (int i = 0; i < *nsrc - 1; i++)
        src[i] = src[i + 1];
    (*nsrc)--;
    return 1;
}

static int model_rotate(int *s, int n, int reverse)
{
    int keep;

    if (n < 2)
        return 0;
    if (reverse) {
        keep = s[n - 1];
        for (int i = n - 1; i > 0; i--)
            s[i] = s[i - 1];
        s[0] = keep;
        return 1;
    }
    keep = s[0];
    for (int i = 0; i < n - 1; i++)
        s[i] = s[i + 1];
    s[n - 1] = keep;
    return 1;
}

static int model_apply(model *m, int op)
{
    int changed;

    switch (op) {
    case 0:
        return model_swap(m->a, m->na);
    case 1:
        return model_swap(m->b, m->nb);
    case 2:
        changed = model_swap(m->a, m->na);
        return model_swap(m->b, m->nb) | changed;
    case 3:
        return model_push(m->a, &m->na, m->b, &m->nb);
    case 4:
        return model_push(m->b, &m->nb, m->a, &m->na);
    case 5:
        return model_rotate(m->a, m->na, 0);
    case 6:
        return model_rotate(m->b, m->nb, 0);
    case 7:
        changed = model_rotate(m->a, m->na, 0);
        return model_rotate(m->b, m->nb, 0) | changed;
    case 8:
        return model_rotate(m->a, m->na, 1);
    case 9:
        return model_rotate(m->b, m->nb, 1);
    default:
        changed = model_rotate(m->a, m->na, 1);
        return model_rotate(m->b, m->nb, 1) | changed;
    }
}

static int model_equal(const model *x, const model *y)
{
    return x->na == y->na && x->nb == y->nb &&
           memcmp(x->a, y->a, (size_t)x->na * sizeof(int)) == 0 &&
           memcmp(x->b, y->b, (size_t)x->nb * sizeof(int)) == 0;
}

static int find(const graph *g, const model *m)
{
    for (int i = 0; i < g->count; i++) {
        if (model_equal(&g->states[i], m))
            return i;
    }
    return -1;
}

static void build_graph(graph *g, int n)
{
    model goal = {{0}, n, {0}, 0};

    for (int i = 0; i < n; i++)
        goal.a[i] = i;
    g->states[0] = goal;
    g->dist[0] = 0;
    g->count = 1;
    for (int head = 0; head < g->count; head++) {
        for (int op = 0; op < 11; op++) {
            model next = g->states[head];

            if (!model_apply(&next, op) || find(g, &next) >= 0)
                continue;
            if (g->count == MAX_STATES) {
                ps_test_failures++;
                return;
            }
            g->states[g->count] = next;
            g->dist[g->count] = g->dist[head] + 1;
            g->count++;
        }
    }
}

static int shortest(const graph *g, const int *perm, int n)
{
    model m = {{0}, n, {0}, 0};
    int i;

    memcpy(m.a, perm, (size_t)n * sizeof(int));
    i = find(g, &m);
    return i < 0 ? -1 : g->dist[i];
}

static size_t check_perm(const graph *g, const int *perm, int n)
{
    ps_state *s = ps_state_create((size_t)n);
    ps_ops ops = {NULL, 0, 0};
    int expected = shortest(g, perm, n);
    size_t len;

    if (s == NULL) {
        ps_test_failures++;
        return 0;
    }
    for (int i = 0; i < n; i++)
        ps_stack_push_bottom(&s->a, perm[i]);
    CHECK_INT(ps_sort_small(s, &ops), 1);
    for (size_t i = 0; i < ops.size; i++)
        ps_apply(s, ops.items[i]);
    if (!ps_state_is_sorted(s) || (int)ops.size != expected) {
        fprintf(stderr, "ps_sort_small:");
        for (int i = 0; i < n; i++)
            fprintf(stderr, " %d", perm[i]);
        fprintf(stderr, ": %zu ops, sorted %d, shortest %d\n", ops.size,
                ps_state_is_sorted(s), expected);
        ps_test_failures++;
    }
    len = ops.size;
    ps_ops_free(&ops);
    ps_state_destroy(s);
    return len;
}

static void swap_ints(int *p, int i, int j)
{
    int tmp = p[i];

    p[i] = p[j];
    p[j] = tmp;
}

static int next_perm(int *p, int n)
{
    int i = n - 2;
    int j = n - 1;

    while (i >= 0 && p[i] >= p[i + 1])
        i--;
    if (i < 0)
        return 0;
    while (p[j] <= p[i])
        j--;
    swap_ints(p, i, j);
    for (int l = i + 1, r = n - 1; l < r; l++, r--)
        swap_ints(p, l, r);
    return 1;
}

int main(void)
{
    static const size_t factorial[MAX_N + 1] = {1, 1, 2, 6, 24, 120};
    graph *g = malloc(sizeof(*g));

    if (g == NULL)
        return 1;

    // ps_sort_small
    for (int n = 0; n <= MAX_N; n++) {
        int perm[MAX_N];
        size_t longest = 0;
        size_t count = 0;

        build_graph(g, n);
        for (int i = 0; i < n; i++)
            perm[i] = i;
        do {
            size_t len = check_perm(g, perm, n);

            if (len > longest)
                longest = len;
            count++;
        } while (next_perm(perm, n));
        if (n == 3)
            CHECK_INT(longest <= 2, 1);
        if (n == 5)
            CHECK_INT(longest <= 12, 1);
        CHECK_INT(count, factorial[n]);
    }
    {
        ps_state *s = ps_state_create(6);
        ps_ops ops = {NULL, 0, 0};

        if (s != NULL) {
            for (int i = 0; i < 6; i++)
                ps_stack_push_bottom(&s->a, 5 - i);
            CHECK_INT(ps_sort_small(s, &ops), 0);
            CHECK_INT(ops.size, 0);
        }
        ps_state_destroy(s);
    }

    free(g);
    return TEST_RESULT();
}
