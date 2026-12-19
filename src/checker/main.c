#include "kit/print.h"
#include "ps_op.h"
#include "ps_ops.h"
#include "ps_parse.h"
#include "ps_stack.h"

static int error(ps_state *s)
{
    ps_state_destroy(s);
    kit_putstr_fd("Error\n", 2);
    return 1;
}

int main(int argc, char **argv)
{
    ps_state *s;
    ps_ops ops;

    if (argc < 2)
        return 0;
    s = ps_parse(argc - 1, argv + 1);
    if (s == NULL)
        return error(NULL);
    if (!ps_read_ops(0, &ops))
        return error(s);
    for (size_t i = 0; i < ops.size; i++)
        ps_apply(s, ops.items[i]);
    if (ps_state_is_sorted(s))
        kit_putstr_fd("OK\n", 1);
    else
        kit_putstr_fd("KO\n", 1);
    ps_ops_free(&ops);
    ps_state_destroy(s);
    return 0;
}
