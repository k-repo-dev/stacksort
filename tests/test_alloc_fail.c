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

    return TEST_RESULT();
}
