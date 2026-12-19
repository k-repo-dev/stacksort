#ifndef PS_PLAYER_H
#define PS_PLAYER_H

#include "ps_ops.h"
#include "ps_stack.h"
#include <stddef.h>

typedef struct ps_player {
    ps_state *state;
    const ps_ops *ops;
    unsigned char *changed;
    size_t step;
} ps_player;

int ps_player_init(ps_player *p, ps_state *state, const ps_ops *ops);
void ps_player_free(ps_player *p);
int ps_player_forward(ps_player *p);
int ps_player_back(ps_player *p);

#endif
