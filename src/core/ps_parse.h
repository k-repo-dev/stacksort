#ifndef PS_PARSE_H
#define PS_PARSE_H

#include "ps_stack.h"

ps_state *ps_parse(int count, char **args);
int ps_normalize(ps_stack *a);

#endif
