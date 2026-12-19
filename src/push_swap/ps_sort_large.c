#include "ps_sort_large.h"
#include <stdlib.h>

#define PS_SPLIT_MIN 75

typedef struct sorter {
    ps_state *s;
    ps_ops *out;
    size_t n;
    int *seq;
    size_t *tails;
    size_t *prev;
    unsigned char *keep;
} sorter;

typedef struct move {
    size_t ra;
    size_t rb;
    size_t rra;
    size_t rrb;
    size_t cost;
} move;

static int run(sorter *t, enum ps_op op, size_t times)
{
    for (size_t i = 0; i < times; i++) {
        ps_apply(t->s, op);
        if (!ps_ops_push(t->out, op))
            return 0;
    }
    return 1;
}

static size_t lis_from(sorter *t, const int *v)
{
    size_t len = 0;

    for (size_t i = 0; i < t->n; i++) {
        size_t low = 0;
        size_t high = len;

        while (low < high) {
            size_t mid = low + (high - low) / 2;

            if (v[t->tails[mid]] < v[i])
                low = mid + 1;
            else
                high = mid;
        }
        t->prev[i] = low > 0 ? t->tails[low - 1] : t->n;
        t->tails[low] = i;
        if (low == len)
            len++;
    }
    return len;
}

static size_t choose_keep(sorter *t)
{
    size_t best = 0;

    for (size_t i = 0; i < t->n; i++) {
        t->seq[i] = ps_stack_at(&t->s->a, i);
        t->seq[i + t->n] = t->seq[i];
    }
    for (size_t rot = 0; rot < t->n; rot++) {
        const int *v = t->seq + rot;
        size_t len = lis_from(t, v);

        if (len < best)
            rot += best - len;
        if (len <= best)
            continue;
        best = len;
        for (size_t i = 0; i < t->n; i++)
            t->keep[i] = 0;
        for (size_t i = t->tails[len - 1]; i < t->n; i = t->prev[i])
            t->keep[v[i]] = 1;
    }
    return best;
}

static int push_rest(sorter *t, size_t to_push)
{
    int pending_rb = 0;

    while (to_push > 0) {
        int top = ps_stack_top(&t->s->a);

        if (t->keep[top]) {
            if (!run(t, pending_rb ? PS_OP_RR : PS_OP_RA, 1))
                return 0;
            pending_rb = 0;
            continue;
        }
        if ((pending_rb && !run(t, PS_OP_RB, 1)) || !run(t, PS_OP_PB, 1))
            return 0;
        pending_rb =
            t->n >= PS_SPLIT_MIN && (size_t)top < t->n / 2 && t->s->b.size > 1;
        to_push--;
    }
    return !pending_rb || run(t, PS_OP_RB, 1);
}

static size_t snapshot_a(sorter *t)
{
    const ps_stack *a = &t->s->a;
    size_t min = 0;

    for (size_t i = 1; i < a->size; i++) {
        if (ps_stack_at(a, i) < ps_stack_at(a, min))
            min = i;
    }
    for (size_t k = 0; k < a->size; k++)
        t->seq[k] = ps_stack_at(a, (min + k) % a->size);
    return min;
}

static size_t target_in_a(const sorter *t, size_t na, size_t min, int value)
{
    size_t low = 0;
    size_t high = na;

    if (na == 0)
        return 0;
    while (low < high) {
        size_t mid = low + (high - low) / 2;

        if (t->seq[mid] < value)
            low = mid + 1;
        else
            high = mid;
    }
    return (min + low) % na;
}

static size_t max_of(size_t x, size_t y)
{
    return x > y ? x : y;
}

static move cheapest_combination(size_t ia, size_t na, size_t ib, size_t nb)
{
    move m = {ia, ib, 0, 0, max_of(ia, ib)};
    size_t down_a = (na - ia) % na;
    size_t down_b = (nb - ib) % nb;

    if (max_of(down_a, down_b) < m.cost)
        m = (move){0, 0, down_a, down_b, max_of(down_a, down_b)};
    if (ia + down_b < m.cost)
        m = (move){ia, 0, 0, down_b, ia + down_b};
    if (down_a + ib < m.cost)
        m = (move){0, ib, down_a, 0, down_a + ib};
    return m;
}

static int do_move(sorter *t, const move *m)
{
    size_t rr = m->ra < m->rb ? m->ra : m->rb;
    size_t rrr = m->rra < m->rrb ? m->rra : m->rrb;

    return run(t, PS_OP_RR, rr) && run(t, PS_OP_RA, m->ra - rr) &&
           run(t, PS_OP_RB, m->rb - rr) && run(t, PS_OP_RRR, rrr) &&
           run(t, PS_OP_RRA, m->rra - rrr) && run(t, PS_OP_RRB, m->rrb - rrr) &&
           run(t, PS_OP_PA, 1);
}

static int insert_back(sorter *t)
{
    while (t->s->b.size > 0) {
        const ps_stack *a = &t->s->a;
        const ps_stack *b = &t->s->b;
        size_t min = snapshot_a(t);
        move best = {0, 0, 0, 0, (size_t)-1};
        size_t best_j = 0;

        for (size_t d = 0; d <= best.cost && 2 * d < b->size; d++) {
            size_t ends[2] = {d, b->size - 1 - d};

            for (size_t k = 0; k < 2; k++) {
                size_t j = ends[k];
                size_t ia = target_in_a(t, a->size, min, ps_stack_at(b, j));
                move m = cheapest_combination(ia, a->size, j, b->size);

                if (m.cost < best.cost || (m.cost == best.cost && j < best_j)) {
                    best = m;
                    best_j = j;
                }
            }
        }
        if (!do_move(t, &best))
            return 0;
    }
    return 1;
}

static int finish_rotation(sorter *t)
{
    const ps_stack *a = &t->s->a;
    size_t min = 0;

    for (size_t i = 1; i < a->size; i++) {
        if (ps_stack_at(a, i) < ps_stack_at(a, min))
            min = i;
    }
    if (min <= a->size - min)
        return run(t, PS_OP_RA, min);
    return run(t, PS_OP_RRA, a->size - min);
}

static int done(sorter *t, int ok)
{
    free(t->seq);
    free(t->tails);
    free(t->prev);
    free(t->keep);
    ps_state_destroy(t->s);
    return ok;
}

int ps_sort_large(const ps_state *start, ps_ops *out)
{
    sorter t;
    size_t kept;

    t.n = start->a.size;
    t.out = out;
    t.s = ps_state_create(t.n);
    t.seq = malloc((2 * t.n + 1) * sizeof(*t.seq));
    t.tails = malloc((t.n + 1) * sizeof(*t.tails));
    t.prev = malloc((t.n + 1) * sizeof(*t.prev));
    t.keep = malloc(t.n + 1);
    if (t.s == NULL || t.seq == NULL || t.tails == NULL || t.prev == NULL ||
        t.keep == NULL || start->b.size != 0)
        return done(&t, 0);
    for (size_t i = 0; i < t.n; i++) {
        int rank = ps_stack_at(&start->a, i);

        if (rank < 0 || (size_t)rank >= t.n)
            return done(&t, 0);
        ps_stack_push_bottom(&t.s->a, rank);
    }
    if (t.n < 2)
        return done(&t, 1);
    kept = choose_keep(&t);
    if (!push_rest(&t, t.n - kept) || !insert_back(&t) || !finish_rotation(&t))
        return done(&t, 0);
    return done(&t, 1);
}
