#include "ps_sort.h"
#include "ps_optimize.h"
#include "ps_sort_large.h"
#include "ps_sort_small.h"

int ps_sort(const ps_state *start, ps_ops *out)
{
    size_t n = start->a.size + start->b.size;

    if (n <= PS_SMALL_MAX && !ps_sort_small(start, out))
        return 0;
    if (n > PS_SMALL_MAX && !ps_sort_large(start, out))
        return 0;
    return ps_optimize(start, out);
}
