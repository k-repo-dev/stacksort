#include "ps_sort_small.h"
#include <stdlib.h>

typedef struct search {
    size_t n;
    int *parent;
    unsigned char *via;
    unsigned int *queue;
    ps_state *work;
} search;

static unsigned int encode(const ps_state *s)
{
    unsigned int key = (unsigned int)s->a.size;
    unsigned int shift = 3;

    for (size_t i = 0; i < s->a.size; i++, shift += 3)
        key |= (unsigned int)ps_stack_at(&s->a, i) << shift;
    for (size_t i = 0; i < s->b.size; i++, shift += 3)
        key |= (unsigned int)ps_stack_at(&s->b, i) << shift;
    return key;
}

static void decode(unsigned int key, size_t n, ps_state *s)
{
    size_t na = key & 7;

    s->a.start = 0;
    s->a.size = 0;
    s->b.start = 0;
    s->b.size = 0;
    for (size_t i = 0; i < n; i++) {
        int value = (int)((key >> (3 + 3 * i)) & 7);

        if (i < na)
            ps_stack_push_bottom(&s->a, value);
        else
            ps_stack_push_bottom(&s->b, value);
    }
}

static unsigned int sorted_key(size_t n)
{
    unsigned int key = (unsigned int)n;

    for (size_t i = 0; i < n; i++)
        key |= (unsigned int)i << (3 + 3 * i);
    return key;
}

static int finish(search *s, int ok)
{
    free(s->parent);
    free(s->via);
    free(s->queue);
    ps_state_destroy(s->work);
    return ok;
}

static void explore(search *s, unsigned int start, unsigned int goal)
{
    size_t head = 0;
    size_t tail = 0;

    s->parent[start] = (int)start;
    s->queue[tail++] = start;
    while (head < tail && s->parent[goal] < 0) {
        unsigned int key = s->queue[head++];

        for (int op = 0; op < PS_OP_COUNT; op++) {
            unsigned int next;

            decode(key, s->n, s->work);
            if (!ps_apply(s->work, (enum ps_op)op))
                continue;
            next = encode(s->work);
            if (s->parent[next] >= 0)
                continue;
            s->parent[next] = (int)key;
            s->via[next] = (unsigned char)op;
            s->queue[tail++] = next;
        }
    }
}

static int write_path(const search *s, unsigned int start, unsigned int goal,
                      ps_ops *out)
{
    size_t len = 0;
    size_t end;

    for (unsigned int k = goal; k != start; k = (unsigned int)s->parent[k])
        len++;
    for (size_t i = 0; i < len; i++) {
        if (!ps_ops_push(out, PS_OP_SA))
            return 0;
    }
    end = out->size;
    for (unsigned int k = goal; k != start; k = (unsigned int)s->parent[k])
        out->items[--end] = (enum ps_op)s->via[k];
    return 1;
}

int ps_sort_small(const ps_state *start, ps_ops *out)
{
    search s;
    size_t table;
    unsigned int from;
    unsigned int goal;

    s.n = start->a.size + start->b.size;
    if (s.n > PS_SMALL_MAX)
        return 0;
    table = (size_t)1 << (3 + 3 * s.n);
    s.parent = malloc(table * sizeof(*s.parent));
    s.via = malloc(table * sizeof(*s.via));
    s.queue = malloc(table * sizeof(*s.queue));
    s.work = ps_state_create(s.n);
    if (s.parent == NULL || s.via == NULL || s.queue == NULL || s.work == NULL)
        return finish(&s, 0);
    for (size_t i = 0; i < table; i++)
        s.parent[i] = -1;
    from = encode(start);
    goal = sorted_key(s.n);
    explore(&s, from, goal);
    if (s.parent[goal] < 0)
        return finish(&s, 0);
    return finish(&s, write_path(&s, from, goal, out));
}
