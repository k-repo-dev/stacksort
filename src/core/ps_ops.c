#include "ps_ops.h"
#include "kit/io.h"
#include "kit/memory.h"
#include "kit/string.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

int ps_ops_push(ps_ops *ops, enum ps_op op)
{
    if (ops->size == ops->cap) {
        size_t cap = ops->cap == 0 ? 16 : ops->cap * 2;
        enum ps_op *items = malloc(cap * sizeof(*items));

        if (items == NULL)
            return 0;
        if (ops->size > 0)
            kit_memcpy(items, ops->items, ops->size * sizeof(*items));
        free(ops->items);
        ops->items = items;
        ops->cap = cap;
    }
    ops->items[ops->size++] = op;
    return 1;
}

static int parse_line(const char *line, enum ps_op *op)
{
    size_t len = kit_strlen(line);

    if (len < 2 || line[len - 1] != '\n')
        return 0;
    return ps_op_parse(line, len - 1, op);
}

static int fail(int fd, ps_ops *ops)
{
    kit_get_next_line_reset(fd);
    ps_ops_free(ops);
    return 0;
}

int ps_read_ops(int fd, ps_ops *out)
{
    char *line;
    enum ps_op op;
    int ok;

    out->items = NULL;
    out->size = 0;
    out->cap = 0;
    while (1) {
        errno = 0;
        line = kit_get_next_line(fd);
        if (line == NULL)
            return errno == 0 ? 1 : fail(fd, out);
        ok = parse_line(line, &op);
        free(line);
        if (!ok || !ps_ops_push(out, op))
            return fail(fd, out);
    }
}

void ps_ops_free(ps_ops *ops)
{
    free(ops->items);
    ops->items = NULL;
    ops->size = 0;
    ops->cap = 0;
}

static int write_all(int fd, const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, buf, len);

        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return 0;
        buf += n;
        len -= (size_t)n;
    }
    return 1;
}

int ps_ops_print(const ps_ops *ops, int fd)
{
    char *buf;
    size_t len = 0;
    int ok;

    if (ops->size == 0)
        return 1;
    buf = malloc(ops->size * 4);
    if (buf == NULL)
        return 0;
    for (size_t i = 0; i < ops->size; i++) {
        const char *name = ps_op_name(ops->items[i]);

        for (size_t j = 0; name[j] != '\0'; j++)
            buf[len++] = name[j];
        buf[len++] = '\n';
    }
    ok = write_all(fd, buf, len);
    free(buf);
    return ok;
}
