#include "ps_parse.h"
#include "kit/ascii.h"
#include "kit/string.h"
#include <limits.h>
#include <stdlib.h>

static size_t count_numbers(const char *s)
{
    size_t count = 0;

    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] != ' ' && (i == 0 || s[i - 1] == ' '))
            count++;
    }
    return count;
}

static int parse_int(const char *s, int *out)
{
    int negative = 0;
    int value = 0;
    size_t i = 0;

    if (s[i] == '+' || s[i] == '-') {
        negative = s[i] == '-';
        i++;
    }
    if (s[i] == '\0')
        return 0;
    for (; s[i] != '\0'; i++) {
        int digit;

        if (!kit_isdigit((unsigned char)s[i]))
            return 0;
        digit = s[i] - '0';
        if (value < INT_MIN / 10 ||
            (value == INT_MIN / 10 && digit > -(INT_MIN % 10)))
            return 0;
        value = value * 10 - digit;
    }
    if (!negative && value == INT_MIN)
        return 0;
    *out = negative ? value : -value;
    return 1;
}

static void free_words(char **words)
{
    for (size_t i = 0; words[i] != NULL; i++)
        free(words[i]);
    free((void *)words);
}

static int push_numbers(ps_stack *a, const char *arg)
{
    char **words = kit_split(arg, ' ');
    int value;

    if (words == NULL)
        return 0;
    for (size_t i = 0; words[i] != NULL; i++) {
        if (!parse_int(words[i], &value)) {
            free_words(words);
            return 0;
        }
        ps_stack_push_bottom(a, value);
    }
    free_words(words);
    return 1;
}

static void merge_sort(int *values, int *tmp, size_t n)
{
    size_t mid = n / 2;
    size_t i = 0;
    size_t j = mid;
    size_t k = 0;

    if (n < 2)
        return;
    merge_sort(values, tmp, mid);
    merge_sort(values + mid, tmp, n - mid);
    while (i < mid && j < n) {
        if (values[i] <= values[j])
            tmp[k++] = values[i++];
        else
            tmp[k++] = values[j++];
    }
    while (i < mid)
        tmp[k++] = values[i++];
    while (j < n)
        tmp[k++] = values[j++];
    for (k = 0; k < n; k++)
        values[k] = tmp[k];
}

static int *sorted_unique(const ps_stack *a)
{
    int *sorted = malloc(2 * a->size * sizeof(*sorted));

    if (sorted == NULL)
        return NULL;
    for (size_t i = 0; i < a->size; i++)
        sorted[i] = ps_stack_at(a, i);
    merge_sort(sorted, sorted + a->size, a->size);
    for (size_t i = 1; i < a->size; i++) {
        if (sorted[i - 1] == sorted[i]) {
            free(sorted);
            return NULL;
        }
    }
    return sorted;
}

static int rank_of(const int *sorted, size_t n, int value)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t mid = low + (high - low) / 2;

        if (sorted[mid] < value)
            low = mid + 1;
        else
            high = mid;
    }
    return (int)low;
}

int ps_normalize(ps_stack *a)
{
    size_t n = a->size;
    int *sorted;

    if (n == 0)
        return 1;
    sorted = sorted_unique(a);
    if (sorted == NULL)
        return 0;
    for (size_t i = 0; i < n; i++) {
        int value = ps_stack_pop_top(a);

        ps_stack_push_bottom(a, rank_of(sorted, n, value));
    }
    free(sorted);
    return 1;
}

ps_state *ps_parse(int count, char **args)
{
    size_t n = 0;
    ps_state *s;
    int *sorted;

    for (int i = 0; i < count; i++) {
        size_t numbers = count_numbers(args[i]);

        if (numbers == 0)
            return NULL;
        n += numbers;
    }
    s = ps_state_create(n);
    if (s == NULL)
        return NULL;
    for (int i = 0; i < count; i++) {
        if (!push_numbers(&s->a, args[i])) {
            ps_state_destroy(s);
            return NULL;
        }
    }
    if (n == 0)
        return s;
    sorted = sorted_unique(&s->a);
    if (sorted == NULL) {
        ps_state_destroy(s);
        return NULL;
    }
    free(sorted);
    return s;
}
