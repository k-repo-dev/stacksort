#include "ps_strategies.h"
#include "ps_sort_large.h"

typedef struct work {
    ps_state *s;
    ps_ops *out;
} work;

const ps_strategy *ps_strategies(size_t *count)
{
    static const ps_strategy table[] = {
        {"lis", ps_sort_large},
        {"radix", ps_strategy_radix},
        {"chunks", ps_strategy_chunks},
    };

    *count = sizeof(table) / sizeof(table[0]);
    return table;
}

static int step(work *w, enum ps_op op, size_t times)
{
    for (size_t i = 0; i < times; i++) {
        ps_apply(w->s, op);
        if (!ps_ops_push(w->out, op))
            return 0;
    }
    return 1;
}

static ps_state *rank_copy(const ps_state *start)
{
    size_t n = start->a.size;
    ps_state *s;

    if (start->b.size != 0)
        return NULL;
    s = ps_state_create(n);
    if (s == NULL)
        return NULL;
    for (size_t i = 0; i < n; i++) {
        int rank = ps_stack_at(&start->a, i);

        if (rank < 0 || (size_t)rank >= n) {
            ps_state_destroy(s);
            return NULL;
        }
        ps_stack_push_bottom(&s->a, rank);
    }
    return s;
}

static int finish(work *w, int ok)
{
    ps_state_destroy(w->s);
    return ok;
}

int ps_strategy_radix(const ps_state *start, ps_ops *out)
{
    work w = {rank_copy(start), out};
    size_t bits = 0;

    if (w.s == NULL)
        return 0;
    while (w.s->a.size > 1 && ((w.s->a.size - 1) >> bits) != 0)
        bits++;
    for (size_t bit = 0; bit < bits; bit++) {
        size_t count = w.s->a.size;

        for (size_t i = 0; i < count; i++) {
            int top = ps_stack_top(&w.s->a);
            enum ps_op op = ((top >> bit) & 1) ? PS_OP_RA : PS_OP_PB;

            if (!step(&w, op, 1))
                return finish(&w, 0);
        }
        if (!step(&w, PS_OP_PA, w.s->b.size))
            return finish(&w, 0);
    }
    return finish(&w, 1);
}

static size_t chunk_count(size_t n)
{
    size_t root = 0;

    while ((root + 1) * (root + 1) <= n)
        root++;
    return root < 2 ? 1 : (root + 1) / 2;
}

static int bring_chunk_to_top(work *w, int lo, int hi)
{
    const ps_stack *a = &w->s->a;
    size_t first = a->size;
    size_t last = 0;

    for (size_t i = 0; i < a->size; i++) {
        int rank = ps_stack_at(a, i);

        if (rank < lo || rank >= hi)
            continue;
        if (first == a->size)
            first = i;
        last = i;
    }
    if (first <= a->size - last)
        return step(w, PS_OP_RA, first);
    return step(w, PS_OP_RRA, a->size - last);
}

static int bring_max_to_top(work *w)
{
    const ps_stack *b = &w->s->b;
    size_t max = 0;

    for (size_t i = 1; i < b->size; i++) {
        if (ps_stack_at(b, i) > ps_stack_at(b, max))
            max = i;
    }
    if (max <= b->size - max)
        return step(w, PS_OP_RB, max);
    return step(w, PS_OP_RRB, b->size - max);
}

int ps_strategy_chunks(const ps_state *start, ps_ops *out)
{
    work w = {rank_copy(start), out};
    size_t n;
    size_t k;
    size_t width;

    if (w.s == NULL)
        return 0;
    n = w.s->a.size;
    k = chunk_count(n);
    width = (n + k - 1) / k;
    for (size_t c = 0; c < k; c++) {
        size_t lo = c * width;
        size_t hi = lo + width < n ? lo + width : n;

        for (size_t left = hi > lo ? hi - lo : 0; left > 0; left--) {
            if (!bring_chunk_to_top(&w, (int)lo, (int)hi) ||
                !step(&w, PS_OP_PB, 1))
                return finish(&w, 0);
        }
    }
    while (w.s->b.size > 0) {
        if (!bring_max_to_top(&w) || !step(&w, PS_OP_PA, 1))
            return finish(&w, 0);
    }
    return finish(&w, 1);
}
