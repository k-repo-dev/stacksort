#define _POSIX_C_SOURCE 200809L

#include "ps_ops.h"
#include "ps_test.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int read_from(const char *input, size_t len, ps_ops *out)
{
    int fds[2];
    int ok;

    if (pipe(fds) != 0) {
        ps_test_failures++;
        return -1;
    }
    if (len > 0 && write(fds[1], input, len) != (ssize_t)len)
        ps_test_failures++;
    close(fds[1]);
    ok = ps_read_ops(fds[0], out);
    close(fds[0]);
    return ok;
}

static void check_valid(const char *input, size_t n, const enum ps_op *expected)
{
    ps_ops ops;
    int ok = read_from(input, strlen(input), &ops);

    if (ok == 1 && ops.size == n &&
        (n == 0 || memcmp(ops.items, expected, n * sizeof(*expected)) == 0)) {
        ps_ops_free(&ops);
        return;
    }
    fprintf(stderr, "ps_read_ops rejected or misread \"%s\"\n", input);
    ps_test_failures++;
    if (ok == 1)
        ps_ops_free(&ops);
}

static void check_invalid(const char *input, size_t len)
{
    ps_ops ops;

    if (read_from(input, len, &ops) != 0) {
        fprintf(stderr, "ps_read_ops accepted \"%s\"\n", input);
        ps_test_failures++;
        ps_ops_free(&ops);
        return;
    }
    CHECK_INT(ops.items == NULL, 1);
    CHECK_INT(ops.size, 0);
}

static void check_many(size_t n)
{
    char *input = malloc(n * 4 + 1);
    size_t len = 0;
    ps_ops ops;

    if (input == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < n; i++) {
        const char *name = ps_op_name((enum ps_op)(i % PS_OP_COUNT));

        memcpy(input + len, name, strlen(name));
        len += strlen(name);
        input[len++] = '\n';
    }
    if (read_from(input, len, &ops) != 1) {
        fprintf(stderr, "ps_read_ops failed on %zu lines\n", n);
        ps_test_failures++;
        free(input);
        return;
    }
    CHECK_INT(ops.size, n);
    for (size_t i = 0; i < ops.size; i++) {
        if (ops.items[i] != (enum ps_op)(i % PS_OP_COUNT)) {
            fprintf(stderr, "ps_read_ops: line %zu misread\n", i);
            ps_test_failures++;
            break;
        }
    }
    ps_ops_free(&ops);
    free(input);
}

int main(void)
{
    // ps_read_ops valid
    check_valid("", 0, NULL);
    check_valid("sa\n", 1, (enum ps_op[]){PS_OP_SA});
    check_valid(
        "rra\npb\nsa\nrra\npa\n", 5,
        (enum ps_op[]){PS_OP_RRA, PS_OP_PB, PS_OP_SA, PS_OP_RRA, PS_OP_PA});
    check_valid("sa\nsb\nss\npa\npb\nra\nrb\nrr\nrra\nrrb\nrrr\n", 11,
                (enum ps_op[]){PS_OP_SA, PS_OP_SB, PS_OP_SS, PS_OP_PA, PS_OP_PB,
                               PS_OP_RA, PS_OP_RB, PS_OP_RR, PS_OP_RRA,
                               PS_OP_RRB, PS_OP_RRR});
    check_many(1);
    check_many(16);
    check_many(17);
    check_many(10000);

    // ps_read_ops invalid
    check_invalid("ra \n", 4);
    check_invalid(" ra\n", 4);
    check_invalid("RA\n", 3);
    check_invalid("rrrr\n", 5);
    check_invalid("s\n", 2);
    check_invalid("\n", 1);
    check_invalid("sa\n\npb\n", 7);
    check_invalid("sa\npb", 5);
    check_invalid("sa", 2);
    check_invalid("sa\r\n", 4);
    check_invalid("sa\npb\nxx\nra\nrb\nrr\n", 18);
    check_invalid("sa\0\n", 4);
    check_invalid("pb\nsa\0b\n", 8);

    return TEST_RESULT();
}
