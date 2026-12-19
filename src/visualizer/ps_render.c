#define _POSIX_C_SOURCE 200809L // NOLINT(bugprone-reserved-identifier)

#include "ps_render.h"

typedef struct frame {
    char *buf;
    size_t len;
} frame;

typedef struct layout {
    size_t total;
    size_t group;
    size_t half;
} layout;

static void put_str(frame *f, const char *s)
{
    for (size_t i = 0; s[i] != '\0'; i++)
        f->buf[f->len++] = s[i];
}

static void put_chars(frame *f, char c, size_t n)
{
    for (size_t i = 0; i < n; i++)
        f->buf[f->len++] = c;
}

static void put_num(frame *f, size_t n)
{
    char digits[24];
    size_t count = 0;

    do {
        digits[count++] = (char)('0' + n % 10);
        n /= 10;
    } while (n > 0);
    while (count > 0)
        f->buf[f->len++] = digits[--count];
}

static int color_of(size_t rank, size_t total)
{
    static const unsigned char gradient[] = {
        21, 27,  33,  39,  45,  51,  50,  49,  48,  47,  46,
        82, 118, 154, 190, 226, 220, 214, 208, 202, 196,
    };
    size_t last = sizeof(gradient) - 1;

    if (total < 2)
        return gradient[0];
    return gradient[rank * last / (total - 1)];
}

static void put_header(frame *f, const ps_frame_info *info, size_t total,
                       size_t cols)
{
    char line[160];
    frame h = {line, 0};

    put_str(&h, info->op_name != NULL ? info->op_name : "-");
    put_str(&h, "  step ");
    put_num(&h, info->step);
    put_str(&h, "/");
    put_num(&h, info->steps);
    put_str(&h, "  ");
    put_num(&h, total);
    put_str(&h, " numbers  ");
    put_str(&h, info->playing ? "playing" : "paused");
    if (h.len > cols)
        h.len = cols;
    for (size_t i = 0; i < h.len; i++)
        f->buf[f->len++] = line[i];
    put_str(f, "\x1b[K");
}

static size_t rows_of(const ps_stack *s, size_t group)
{
    return (s->size + group - 1) / group;
}

static int row_rank(const ps_stack *s, size_t row, size_t group)
{
    size_t end = (row + 1) * group;
    int rank = ps_stack_at(s, row * group);

    if (end > s->size)
        end = s->size;
    for (size_t i = row * group + 1; i < end; i++) {
        if (ps_stack_at(s, i) > rank)
            rank = ps_stack_at(s, i);
    }
    return rank;
}

static size_t put_bar(frame *f, const ps_stack *s, size_t row, const layout *l)
{
    size_t rank = (size_t)row_rank(s, row, l->group);
    size_t len = (rank + 1) * l->half / l->total;

    if (len == 0)
        len = 1;
    put_str(f, "\x1b[48;5;");
    put_num(f, (size_t)color_of(rank, l->total));
    put_str(f, "m");
    put_chars(f, ' ', len);
    put_str(f, "\x1b[0m");
    return len;
}

static void put_row(frame *f, const ps_state *s, size_t row, const layout *l)
{
    int drawable = l->half > 0 && l->total > 0;
    int has_a = drawable && row < rows_of(&s->a, l->group);
    int has_b = drawable && row < rows_of(&s->b, l->group);
    size_t used = 0;

    if (has_a)
        used = put_bar(f, &s->a, row, l);
    if (has_b) {
        put_chars(f, ' ', l->half - used + 1);
        put_bar(f, &s->b, row, l);
    }
    put_str(f, "\x1b[K");
}

size_t ps_render_size(int rows, int cols)
{
    size_t r = rows > 0 ? (size_t)rows : 0;
    size_t c = cols > 0 ? (size_t)cols : 0;

    return r * (c + 64) + 16;
}

size_t ps_render(const ps_state *s, const ps_frame_info *info, int rows,
                 int cols, char *buf)
{
    frame f = {buf, 0};
    layout l;
    size_t avail;

    put_str(&f, "\x1b[H");
    if (rows > 0 && cols > 0) {
        put_header(&f, info, s->a.size + s->b.size, (size_t)cols);
        avail = (size_t)rows - 1;
        l.total = s->a.size + s->b.size;
        l.half = ((size_t)cols - 1) / 2;
        l.group =
            l.total == 0 || avail == 0 ? 1 : (l.total + avail - 1) / avail;
        for (size_t row = 0; row < avail; row++) {
            put_str(&f, "\r\n");
            put_row(&f, s, row, &l);
        }
    }
    put_str(&f, "\x1b[J");
    buf[f.len] = '\0';
    return f.len;
}
