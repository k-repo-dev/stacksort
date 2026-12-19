#ifndef PS_RENDER_H
#define PS_RENDER_H

#include "ps_stack.h"
#include <stddef.h>

typedef struct ps_frame_info {
    const char *op_name;
    size_t step;
    size_t steps;
    int playing;
} ps_frame_info;

size_t ps_render_size(int rows, int cols);
size_t ps_render(const ps_state *s, const ps_frame_info *info, int rows,
                 int cols, char *buf);

#endif
