#include "ps_op.h"
#include "ps_player.h"
#include "ps_render.h"
#include "ps_test.h"
#include <stdlib.h>
#include <string.h>

#define BAR(color, spaces) "\x1b[48;5;" color "m" spaces "\x1b[0m"
#define EOL "\x1b[K"

static unsigned int next_rand(unsigned int *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) & 0x7fff;
}

static ps_state *make_state(size_t na, const int *a, size_t nb, const int *b)
{
    ps_state *s = ps_state_create(na + nb);

    if (s == NULL)
        return NULL;
    for (size_t i = 0; i < na; i++)
        ps_stack_push_bottom(&s->a, a[i]);
    for (size_t i = 0; i < nb; i++)
        ps_stack_push_bottom(&s->b, b[i]);
    return s;
}

static void check_frame(const char *name, const ps_state *s,
                        const ps_frame_info *info, int rows, int cols,
                        const char *expected)
{
    size_t size = ps_render_size(rows, cols);
    char *buf = malloc(size);
    size_t len;

    if (s == NULL || buf == NULL) {
        ps_test_failures++;
        free(buf);
        return;
    }
    len = ps_render(s, info, rows, cols, buf);
    CHECK_INT(len < size, 1);
    CHECK_INT(len, strlen(buf));
    if (strcmp(buf, expected) != 0) {
        fprintf(stderr, "ps_render %s:\n got      \"", name);
        for (size_t i = 0; buf[i] != '\0'; i++)
            fprintf(stderr, buf[i] == '\x1b' ? "\\e" : "%c", buf[i]);
        fprintf(stderr, "\"\n");
        ps_test_failures++;
    }
    free(buf);
}

static void check_size_bound(size_t n, unsigned int seed)
{
    ps_state *s = ps_state_create(n);
    ps_frame_info info = {"rrr", 123456, 9999999, 1};

    if (s == NULL) {
        ps_test_failures++;
        return;
    }
    for (size_t i = 0; i < n; i++) {
        if (next_rand(&seed) % 2 == 0)
            ps_stack_push_bottom(&s->a, (int)i);
        else
            ps_stack_push_bottom(&s->b, (int)i);
    }
    for (int rows = 0; rows <= 40; rows += 3) {
        for (int cols = 0; cols <= 200; cols += 7) {
            size_t size = ps_render_size(rows, cols);
            char *buf = malloc(size);

            if (buf == NULL) {
                ps_test_failures++;
                continue;
            }
            CHECK_INT(ps_render(s, &info, rows, cols, buf) < size, 1);
            free(buf);
        }
    }
    ps_state_destroy(s);
}

static void test_player(size_t n, size_t steps, unsigned int seed)
{
    ps_state *s = ps_state_create(n);
    ps_state *start = ps_state_create(n);
    ps_ops ops = {malloc((steps + 1) * sizeof(enum ps_op)), steps, steps};
    ps_player p;

    if (s == NULL || start == NULL || ops.items == NULL ||
        !ps_player_init(&p, s, &ops)) {
        ps_test_failures++;
        ps_state_destroy(s);
        ps_state_destroy(start);
        free(ops.items);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        int value = (int)(next_rand(&seed) % 1000);

        ps_stack_push_bottom(&s->a, value);
        ps_stack_push_bottom(&start->a, value);
    }
    for (size_t i = 0; i < steps; i++)
        ops.items[i] = (enum ps_op)(next_rand(&seed) % PS_OP_COUNT);

    CHECK_INT(ps_player_back(&p), 0);
    for (size_t i = 0; i < steps; i++)
        CHECK_INT(ps_player_forward(&p), 1);
    CHECK_INT(ps_player_forward(&p), 0);
    CHECK_INT(p.step, steps);
    for (size_t i = 0; i < steps; i++)
        CHECK_INT(ps_player_back(&p), 1);
    CHECK_INT(ps_player_back(&p), 0);
    CHECK_INT(p.step, 0);
    CHECK_INT(s->a.size, start->a.size);
    CHECK_INT(s->b.size, 0);
    for (size_t i = 0; i < s->a.size && i < start->a.size; i++) {
        if (ps_stack_at(&s->a, i) != ps_stack_at(&start->a, i)) {
            fprintf(stderr, "ps_player: n %zu, seed %u, index %zu differs\n", n,
                    seed, i);
            ps_test_failures++;
            break;
        }
    }
    ps_player_free(&p);
    free(ops.items);
    ps_state_destroy(s);
    ps_state_destroy(start);
}

int main(void)
{
    // ps_render
    {
        ps_state *s = make_state(3, (int[]){1, 0, 2}, 0, NULL);
        ps_frame_info info = {NULL, 0, 5, 0};

        check_frame("one row per number", s, &info, 4, 9,
                    "\x1b[H"
                    "-  step 0" EOL "\r\n" BAR("46", "  ") EOL
                    "\r\n" BAR("21", " ") EOL "\r\n" BAR("196", "    ") EOL
                    "\x1b[J");
        ps_state_destroy(s);
    }
    {
        ps_state *s = make_state(1, (int[]){2}, 2, (int[]){0, 1});
        ps_frame_info info = {"pb", 2, 4, 1};

        check_frame("both stacks", s, &info, 4, 20,
                    "\x1b[H"
                    "pb  step 2/4  3 numb" EOL
                    "\r\n" BAR("196", "         ") " " BAR("21", "   ") EOL
                    "\r\n"
                    "          " BAR("46", "      ") EOL "\r\n" EOL "\x1b[J");
        check_frame("both stacks, rows shared", s, &info, 3, 20,
                    "\x1b[H"
                    "pb  step 2/4  3 numb" EOL
                    "\r\n" BAR("196", "         ") " " BAR("46", "      ") EOL
                    "\r\n" EOL "\x1b[J");
        ps_state_destroy(s);
    }
    {
        ps_state *s = make_state(6, (int[]){3, 0, 4, 1, 2, 5}, 0, NULL);
        ps_frame_info info = {NULL, 0, 0, 0};

        check_frame("rows shared", s, &info, 4, 13,
                    "\x1b[H"
                    "-  step 0/0  " EOL "\r\n" BAR("118", "    ") EOL
                    "\r\n" BAR("220", "     ") EOL "\r\n" BAR("196", "      ")
                        EOL "\x1b[J");
        ps_state_destroy(s);
    }
    {
        ps_state *s = make_state(1, (int[]){0}, 0, NULL);
        ps_frame_info info = {NULL, 0, 0, 0};

        check_frame("spare rows", s, &info, 3, 5,
                    "\x1b[H"
                    "-  st" EOL "\r\n" BAR("21", "  ") EOL "\r\n" EOL "\x1b[J");
        check_frame("header only", s, &info, 1, 80,
                    "\x1b[H"
                    "-  step 0/0  1 numbers  paused" EOL "\x1b[J");
        check_frame("no room", s, &info, 0, 0, "\x1b[H\x1b[J");
        ps_state_destroy(s);
    }
    {
        ps_state *s = make_state(0, NULL, 0, NULL);
        ps_frame_info info = {NULL, 0, 0, 1};

        check_frame("empty", s, &info, 2, 40,
                    "\x1b[H"
                    "-  step 0/0  0 numbers  playing" EOL "\r\n" EOL "\x1b[J");
        ps_state_destroy(s);
    }
    check_size_bound(500, 1);
    check_size_bound(7, 2);

    // ps_player
    test_player(0, 20, 1);
    test_player(1, 20, 2);
    for (unsigned int seed = 1; seed <= 50; seed++)
        test_player(10, 300, seed);
    test_player(500, 5000, 99);

    return TEST_RESULT();
}
