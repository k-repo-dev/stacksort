#include "ps_sort.h"
#include "ps_optimize.h"
#include "ps_sort_small.h"
#include "ps_strategies.h"

static int append(ps_ops *out, const ps_ops *ops)
{
    for (size_t i = 0; i < ops->size; i++) {
        if (!ps_ops_push(out, ops->items[i]))
            return 0;
    }
    return 1;
}

static int run_strategies(const ps_state *start, ps_ops *best)
{
    size_t count;
    const ps_strategy *table = ps_strategies(&count);
    int have = 0;

    for (size_t i = 0; i < count; i++) {
        ps_ops candidate = {NULL, 0, 0};

        if (!table[i].run(start, &candidate) ||
            !ps_optimize(start, &candidate)) {
            ps_ops_free(&candidate);
            return 0;
        }
        if (have && candidate.size >= best->size) {
            ps_ops_free(&candidate);
            continue;
        }
        ps_ops_free(best);
        *best = candidate;
        have = 1;
    }
    return 1;
}

int ps_sort(const ps_state *start, ps_ops *out)
{
    size_t n = start->a.size + start->b.size;
    ps_ops best = {NULL, 0, 0};
    int ok;

    if (n <= PS_SMALL_MAX) {
        if (!ps_sort_small(start, &best) || !ps_optimize(start, &best)) {
            ps_ops_free(&best);
            return 0;
        }
    } else if (!run_strategies(start, &best)) {
        ps_ops_free(&best);
        return 0;
    }
    ok = append(out, &best);
    ps_ops_free(&best);
    return ok;
}
