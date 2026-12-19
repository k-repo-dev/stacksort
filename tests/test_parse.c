#include "ps_parse.h"
#include "ps_test.h"
#include <limits.h>
#include <stdlib.h>

#define ARGS(...)                                                              \
    (sizeof((char *[]){__VA_ARGS__}) / sizeof(char *)), (char *[])             \
    {                                                                          \
        __VA_ARGS__                                                            \
    }
#define INTS(...)                                                              \
    (sizeof((int[]){__VA_ARGS__}) / sizeof(int)), (int[])                      \
    {                                                                          \
        __VA_ARGS__                                                            \
    }

static unsigned int next_rand(unsigned int *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) & 0x7fff;
}

static int stack_equals(const ps_stack *s, size_t n, const int *values)
{
    if (s->size != n)
        return 0;
    for (size_t i = 0; i < n; i++) {
        if (ps_stack_at(s, i) != values[i])
            return 0;
    }
    return 1;
}

static void print_args(int count, char **args)
{
    for (int i = 0; i < count; i++)
        fprintf(stderr, " \"%s\"", args[i]);
    fprintf(stderr, "\n");
}

static void check_valid(int count, char **args, size_t n, const int *expected)
{
    ps_state *s = ps_parse(count, args);

    if (s != NULL && stack_equals(&s->a, n, expected) && s->b.size == 0 &&
        s->a.cap == n) {
        ps_state_destroy(s);
        return;
    }
    fprintf(stderr, "ps_parse rejected or misread:");
    print_args(count, args);
    ps_test_failures++;
    ps_state_destroy(s);
}

static void check_invalid(int count, char **args)
{
    ps_state *s = ps_parse(count, args);

    if (s == NULL)
        return;
    fprintf(stderr, "ps_parse accepted:");
    print_args(count, args);
    ps_test_failures++;
    ps_state_destroy(s);
}

static void check_normalize(size_t n, const int *values, const int *ranks)
{
    ps_state *s = ps_state_create(n);

    if (s == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < n; i++)
        ps_stack_push_bottom(&s->a, values[i]);
    CHECK_INT(ps_normalize(&s->a), 1);
    if (!stack_equals(&s->a, n, ranks)) {
        fprintf(stderr, "ps_normalize mismatch for n = %zu\n", n);
        ps_test_failures++;
    }
    ps_state_destroy(s);
}

static void test_normalize_random(size_t n, unsigned int seed)
{
    int *perm = malloc((n + 1) * sizeof(*perm));
    int *values = malloc((n + 1) * sizeof(*values));

    if (perm == NULL || values == NULL) {
        ps_test_failures++;
        free(perm);
        free(values);
        return;
    }
    for (size_t i = 0; i < n; i++)
        perm[i] = (int)i;
    for (size_t i = n; i > 1; i--) {
        size_t j = next_rand(&seed) % i;
        int tmp = perm[i - 1];

        perm[i - 1] = perm[j];
        perm[j] = tmp;
    }
    check_normalize(n, perm, perm);
    for (size_t i = 0; i < n; i++)
        values[i] = perm[i] * 3 - 1000;
    check_normalize(n, values, perm);
    free(perm);
    free(values);
}

int main(void)
{
    // ps_parse valid
    check_valid(ARGS("3", "1", "2"), INTS(3, 1, 2));
    check_valid(ARGS("3 1 2"), INTS(3, 1, 2));
    check_valid(ARGS("3 1", "2"), INTS(3, 1, 2));
    check_valid(ARGS("  3   1 ", " 2  ", "4"), INTS(3, 1, 2, 4));
    check_valid(ARGS("42"), INTS(42));
    check_valid(ARGS("+5", "-5"), INTS(5, -5));
    check_valid(ARGS("007", "-0008", "+0"), INTS(7, -8, 0));
    check_valid(ARGS("2147483647", "-2147483648"), INTS(INT_MAX, INT_MIN));
    check_valid(ARGS("+2147483647 -02147483648"), INTS(INT_MAX, INT_MIN));
    check_valid(ARGS("-0"), INTS(0));
    {
        ps_state *s = ps_parse(0, NULL);

        CHECK_INT(s != NULL, 1);
        if (s != NULL)
            CHECK_INT(s->a.size, 0);
        ps_state_destroy(s);
    }

    // ps_parse invalid
    check_invalid(ARGS(""));
    check_invalid(ARGS("   "));
    check_invalid(ARGS("1", ""));
    check_invalid(ARGS("1 2", "   ", "3"));
    check_invalid(ARGS("-"));
    check_invalid(ARGS("+"));
    check_invalid(ARGS("--5"));
    check_invalid(ARGS("+-5"));
    check_invalid(ARGS("-+5"));
    check_invalid(ARGS("5a"));
    check_invalid(ARGS("a5"));
    check_invalid(ARGS("1.5"));
    check_invalid(ARGS("0x10"));
    check_invalid(ARGS("1\t2"));
    check_invalid(ARGS("1 2", "3-"));
    check_invalid(ARGS("2147483648"));
    check_invalid(ARGS("-2147483649"));
    check_invalid(ARGS("+2147483648"));
    check_invalid(ARGS("4294967296"));
    check_invalid(ARGS("99999999999999999999999"));
    check_invalid(ARGS("1", "1"));
    check_invalid(ARGS("1 2 1"));
    check_invalid(ARGS("0", "-0"));
    check_invalid(ARGS("+0 0"));
    check_invalid(ARGS("007", "7"));
    check_invalid(ARGS("2147483647", "+02147483647"));

    // ps_normalize
    check_normalize(INTS(-5, 42, 7), (int[]){0, 2, 1});
    check_normalize(INTS(INT_MAX, INT_MIN, 0), (int[]){2, 0, 1});
    check_normalize(INTS(100), (int[]){0});
    check_normalize(INTS(1, 2, 3, 4), (int[]){0, 1, 2, 3});
    check_normalize(INTS(4, 3, 2, 1), (int[]){3, 2, 1, 0});
    check_normalize(0, NULL, NULL);
    for (size_t n = 1; n <= 64; n++) {
        for (unsigned int seed = 1; seed <= 20; seed++)
            test_normalize_random(n, seed);
    }
    test_normalize_random(1000, 7);
    {
        ps_state *s = ps_state_create(3);

        if (s != NULL) {
            ps_stack_push_bottom(&s->a, 5);
            ps_stack_push_bottom(&s->a, 9);
            ps_stack_push_bottom(&s->a, 5);
            CHECK_INT(ps_normalize(&s->a), 0);
            CHECK_INT(stack_equals(&s->a, 3, (int[]){5, 9, 5}), 1);
        }
        ps_state_destroy(s);
    }

    return TEST_RESULT();
}
