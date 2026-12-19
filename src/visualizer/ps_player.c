#define _POSIX_C_SOURCE 200809L // NOLINT(bugprone-reserved-identifier)

#include "ps_player.h"
#include <stdlib.h>

int ps_player_init(ps_player *p, ps_state *state, const ps_ops *ops)
{
    size_t slots = ops->size > 0 ? ops->size : 1;

    p->state = state;
    p->ops = ops;
    p->step = 0;
    p->changed = malloc(slots * sizeof(*p->changed));
    return p->changed != NULL;
}

void ps_player_free(ps_player *p)
{
    free(p->changed);
    p->changed = NULL;
}

int ps_player_forward(ps_player *p)
{
    if (p->step == p->ops->size)
        return 0;
    p->changed[p->step] =
        (unsigned char)ps_apply(p->state, p->ops->items[p->step]);
    p->step++;
    return 1;
}

int ps_player_back(ps_player *p)
{
    if (p->step == 0)
        return 0;
    p->step--;
    if (p->changed[p->step])
        ps_apply(p->state, ps_op_inverse(p->ops->items[p->step]));
    return 1;
}
