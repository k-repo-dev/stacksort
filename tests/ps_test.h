#ifndef PS_TEST_H
#define PS_TEST_H

#include <stdio.h>

static int ps_test_failures = 0;

#define CHECK_INT(actual, expected)                                            \
    do {                                                                       \
        long long a_ = (actual);                                               \
        long long e_ = (expected);                                             \
        if (a_ != e_) {                                                        \
            fprintf(stderr, "%s:%d: %s was %lld, expected %lld\n", __FILE__,   \
                    __LINE__, #actual, a_, e_);                                \
            ps_test_failures++;                                                \
        }                                                                      \
    } while (0)

#define TEST_RESULT() (ps_test_failures == 0 ? 0 : 1)

#endif
