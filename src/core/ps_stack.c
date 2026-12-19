#include "ps_stack.h"
#include <stdlib.h>

int ps_stack_create(ps_stack *s, size_t cap)
{
    size_t slots = cap;

    if (slots == 0)
        slots = 1;
    s->data = malloc(slots * sizeof(*s->data));
    s->cap = cap;
    s->start = 0;
    s->size = 0;
    return s->data != NULL;
}

void ps_stack_destroy(ps_stack *s)
{
    free(s->data);
    s->data = NULL;
    s->cap = 0;
    s->start = 0;
    s->size = 0;
}

int ps_stack_top(const ps_stack *s)
{
    return s->data[s->start];
}

int ps_stack_at(const ps_stack *s, size_t i)
{
    return s->data[(s->start + i) % s->cap];
}

void ps_stack_push_top(ps_stack *s, int value)
{
    s->start = (s->start + s->cap - 1) % s->cap;
    s->data[s->start] = value;
    s->size++;
}

void ps_stack_push_bottom(ps_stack *s, int value)
{
    s->data[(s->start + s->size) % s->cap] = value;
    s->size++;
}

int ps_stack_pop_top(ps_stack *s)
{
    int value = s->data[s->start];

    s->start = (s->start + 1) % s->cap;
    s->size--;
    return value;
}

int ps_stack_pop_bottom(ps_stack *s)
{
    s->size--;
    return s->data[(s->start + s->size) % s->cap];
}

ps_state *ps_state_create(size_t n)
{
    ps_state *s = malloc(sizeof(*s));

    if (s == NULL)
        return NULL;
    if (!ps_stack_create(&s->a, n)) {
        free(s);
        return NULL;
    }
    if (!ps_stack_create(&s->b, n)) {
        ps_stack_destroy(&s->a);
        free(s);
        return NULL;
    }
    return s;
}

void ps_state_destroy(ps_state *s)
{
    if (s == NULL)
        return;
    ps_stack_destroy(&s->a);
    ps_stack_destroy(&s->b);
    free(s);
}

int ps_state_is_sorted(const ps_state *s)
{
    if (s->b.size != 0)
        return 0;
    for (size_t i = 1; i < s->a.size; i++) {
        if (ps_stack_at(&s->a, i - 1) > ps_stack_at(&s->a, i))
            return 0;
    }
    return 1;
}
