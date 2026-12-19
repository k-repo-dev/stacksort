#define _POSIX_C_SOURCE 200809L

#include "ps_ops.h"
#include "ps_optimize.h"
#include "ps_parse.h"
#include "ps_sort_large.h"
#include "ps_sort_small.h"
#include "ps_stack.h"
#include "ps_strategies.h"
#include "ps_test.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static size_t malloc_calls;
static size_t fail_at;

void *ps_test_malloc(size_t size);

void *ps_test_malloc(size_t size)
{
    malloc_calls++;
    if (fail_at != 0 && malloc_calls == fail_at)
        return NULL;
    return malloc(size);
}

static void fail_nth(size_t n)
{
    malloc_calls = 0;
    fail_at = n;
}

static void test_parse_case(int count, char **args)
{
    for (size_t nth = 1;; nth++) {
        ps_state *s;

        fail_nth(nth);
        s = ps_parse(count, args);
        if (s != NULL) {
            CHECK_INT(nth > malloc_calls, 1);
            CHECK_INT(malloc_calls > 0, 1);
            ps_state_destroy(s);
            break;
        }
    }
    fail_nth(0);
}

static void test_read_ops_case(const char *input, size_t expected)
{
    for (size_t nth = 1;; nth++) {
        int fds[2];
        ps_ops ops;
        int ok;

        if (pipe(fds) != 0) {
            ps_test_failures++;
            return;
        }
        if (write(fds[1], input, strlen(input)) != (ssize_t)strlen(input))
            ps_test_failures++;
        close(fds[1]);
        fail_nth(nth);
        ok = ps_read_ops(fds[0], &ops);
        close(fds[0]);
        if (!ok) {
            CHECK_INT(ops.items == NULL, 1);
            continue;
        }
        CHECK_INT(ops.size, expected);
        CHECK_INT(nth > malloc_calls, 1);
        ps_ops_free(&ops);
        break;
    }
    fail_nth(0);
}

int main(void)
{
    // ps_state_create
    for (size_t n = 0; n <= 3; n++) {
        ps_state *s;

        for (size_t nth = 1; nth <= 3; nth++) {
            fail_nth(nth);
            s = ps_state_create(n);
            CHECK_INT(s == NULL, 1);
            ps_state_destroy(s);
        }
        fail_nth(0);
        s = ps_state_create(n);
        CHECK_INT(s != NULL, 1);
        CHECK_INT(malloc_calls, 3);
        ps_state_destroy(s);
    }

    // ps_parse
    test_parse_case(1, (char *[]){"3"});
    test_parse_case(3, (char *[]){"3", "1", "2"});
    test_parse_case(2, (char *[]){"3 1   4", " 2 "});

    // ps_normalize
    {
        ps_state *s = ps_state_create(3);

        if (s != NULL) {
            ps_stack_push_bottom(&s->a, 30);
            ps_stack_push_bottom(&s->a, 10);
            ps_stack_push_bottom(&s->a, 20);
            fail_nth(1);
            CHECK_INT(ps_normalize(&s->a), 0);
            CHECK_INT(ps_stack_at(&s->a, 0), 30);
            CHECK_INT(ps_stack_at(&s->a, 2), 20);
            fail_nth(0);
            CHECK_INT(ps_normalize(&s->a), 1);
            CHECK_INT(ps_stack_at(&s->a, 0), 2);
        }
        ps_state_destroy(s);
    }

    // ps_read_ops
    test_read_ops_case("", 0);
    test_read_ops_case("sa\npb\nrra\n", 3);
    {
        char input[20 * 3 + 1];

        for (size_t i = 0; i < 20; i++)
            memcpy(input + i * 3, "ra\n", 3);
        input[20 * 3] = '\0';
        test_read_ops_case(input, 20);
    }

    // ps_ops_push
    {
        ps_ops ops = {NULL, 0, 0};

        for (size_t i = 0; i < 16; i++)
            CHECK_INT(ps_ops_push(&ops, PS_OP_RA), 1);
        fail_nth(1);
        CHECK_INT(ps_ops_push(&ops, PS_OP_RB), 0);
        CHECK_INT(ops.size, 16);
        CHECK_INT(ops.items[15], PS_OP_RA);
        fail_nth(0);
        CHECK_INT(ps_ops_push(&ops, PS_OP_RB), 1);
        CHECK_INT(ops.size, 17);
        ps_ops_free(&ops);
    }

    // ps_sort_small
    {
        ps_state *s = ps_state_create(5);

        if (s != NULL) {
            for (int i = 0; i < 5; i++)
                ps_stack_push_bottom(&s->a, 4 - i);
            for (size_t nth = 1;; nth++) {
                ps_ops ops = {NULL, 0, 0};
                int ok;

                fail_nth(nth);
                ok = ps_sort_small(s, &ops);
                ps_ops_free(&ops);
                if (ok) {
                    CHECK_INT(nth > malloc_calls, 1);
                    break;
                }
            }
            fail_nth(0);
        }
        ps_state_destroy(s);
    }

    // ps_sort_large
    {
        ps_state *s = ps_state_create(8);

        if (s != NULL) {
            for (int i = 0; i < 8; i++)
                ps_stack_push_bottom(&s->a, (i * 5) % 8);
            for (size_t nth = 1;; nth++) {
                ps_ops ops = {NULL, 0, 0};
                int ok;

                fail_nth(nth);
                ok = ps_sort_large(s, &ops);
                ps_ops_free(&ops);
                if (ok) {
                    CHECK_INT(nth > malloc_calls, 1);
                    break;
                }
            }
            fail_nth(0);
        }
        ps_state_destroy(s);
    }

    // ps_optimize
    {
        ps_state *s = ps_state_create(4);
        ps_ops ops = {NULL, 0, 0};

        if (s != NULL) {
            ps_stack_push_bottom(&s->a, 0);
            ps_stack_push_bottom(&s->a, 1);
            ps_stack_push_bottom(&s->b, 2);
            CHECK_INT(ps_ops_push(&ops, PS_OP_RA), 1);
            CHECK_INT(ps_ops_push(&ops, PS_OP_RRA), 1);
            CHECK_INT(ps_ops_push(&ops, PS_OP_SB), 1);
            for (size_t nth = 1; nth <= 3; nth++) {
                fail_nth(nth);
                CHECK_INT(ps_optimize(s, &ops), 0);
                CHECK_INT(ops.size, 3);
            }
            fail_nth(0);
            CHECK_INT(ps_optimize(s, &ops), 1);
            CHECK_INT(ops.size, 0);
        }
        ps_ops_free(&ops);
        ps_state_destroy(s);
    }

    // ps_strategy_radix, ps_strategy_chunks
    {
        ps_state *s = ps_state_create(9);
        ps_strategy_fn runs[] = {ps_strategy_radix, ps_strategy_chunks};

        if (s != NULL) {
            for (int i = 0; i < 9; i++)
                ps_stack_push_bottom(&s->a, (i * 4) % 9);
            for (size_t r = 0; r < 2; r++) {
                for (size_t nth = 1;; nth++) {
                    ps_ops ops = {NULL, 0, 0};
                    int ok;

                    fail_nth(nth);
                    ok = runs[r](s, &ops);
                    ps_ops_free(&ops);
                    if (ok) {
                        CHECK_INT(nth > malloc_calls, 1);
                        break;
                    }
                }
            }
            fail_nth(0);
        }
        ps_state_destroy(s);
    }

    return TEST_RESULT();
}
