#include "ps_parse.h"
#include "ps_stack.h"
#include "ps_test.h"
#include <stdlib.h>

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

    return TEST_RESULT();
}
