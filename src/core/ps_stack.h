#ifndef PS_STACK_H
#define PS_STACK_H

#include <stddef.h>

typedef struct ps_stack {
    int *data;
    size_t cap;
    size_t start;
    size_t size;
} ps_stack;

typedef struct ps_state {
    ps_stack a;
    ps_stack b;
} ps_state;

int ps_stack_create(ps_stack *s, size_t cap);
void ps_stack_destroy(ps_stack *s);
int ps_stack_top(const ps_stack *s);
int ps_stack_at(const ps_stack *s, size_t i);
void ps_stack_push_top(ps_stack *s, int value);
void ps_stack_push_bottom(ps_stack *s, int value);
int ps_stack_pop_top(ps_stack *s);
int ps_stack_pop_bottom(ps_stack *s);

ps_state *ps_state_create(size_t n);
void ps_state_destroy(ps_state *s);
int ps_state_is_sorted(const ps_state *s);

#endif
