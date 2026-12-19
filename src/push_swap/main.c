#include "kit/print.h"
#include "ps_ops.h"
#include "ps_parse.h"
#include "ps_sort_large.h"
#include "ps_sort_small.h"
#include "ps_stack.h"

static int finish(ps_state *s, ps_ops *ops, int status)
{
    ps_ops_free(ops);
    ps_state_destroy(s);
    if (status != 0)
        kit_putstr_fd("Error\n", 2);
    return status;
}

int main(int argc, char **argv)
{
    ps_state *s;
    ps_ops ops = {NULL, 0, 0};
    size_t n;

    if (argc < 2)
        return 0;
    s = ps_parse(argc - 1, argv + 1);
    if (s == NULL || !ps_normalize(&s->a))
        return finish(s, &ops, 1);
    if (ps_state_is_sorted(s))
        return finish(s, &ops, 0);
    n = s->a.size;
    if (n <= PS_SMALL_MAX && !ps_sort_small(s, &ops))
        return finish(s, &ops, 1);
    if (n > PS_SMALL_MAX && !ps_sort_large(s, &ops))
        return finish(s, &ops, 1);
    if (!ps_ops_print(&ops, 1))
        return finish(s, &ops, 1);
    return finish(s, &ops, 0);
}
