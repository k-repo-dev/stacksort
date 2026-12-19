#define _POSIX_C_SOURCE 200809L // NOLINT(bugprone-reserved-identifier)

#include "kit/memory.h"
#include "kit/print.h"
#include "ps_op.h"
#include "ps_ops.h"
#include "ps_parse.h"
#include "ps_player.h"
#include "ps_render.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#define PS_SPEEDS 9
#define PS_ENTER "\x1b[?1049h\x1b[?25l"
#define PS_LEAVE "\x1b[0m\x1b[?25h\x1b[?1049l"

static volatile sig_atomic_t g_interrupted = 0;

typedef struct viewer {
    ps_state *state;
    ps_ops ops;
    ps_player player;
    int tty;
    struct termios saved;
    int raw;
    int playing;
    int speed;
    int rows;
    int cols;
    char *frame;
    int dirty;
    int quit;
} viewer;

static void on_sigint(int sig)
{
    (void)sig;
    g_interrupted = 1;
}

static int delay_ms(int speed)
{
    static const int delays[PS_SPEEDS] = {1000, 500, 250, 100, 50,
                                          25,   10,  5,   1};

    return delays[speed];
}

static int write_all(int fd, const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, buf, len);

        if (n < 0) {
            if (errno == EINTR)
                continue;
            return 0;
        }
        buf += n;
        len -= (size_t)n;
    }
    return 1;
}

static int enter_raw(viewer *v)
{
    struct termios raw;

    if (tcgetattr(v->tty, &v->saved) != 0)
        return 0;
    raw = v->saved;
    raw.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(v->tty, TCSAFLUSH, &raw) != 0)
        return 0;
    v->raw = 1;
    return write_all(1, PS_ENTER, sizeof(PS_ENTER) - 1);
}

static int cleanup(viewer *v, int status)
{
    if (v->raw) {
        write_all(1, PS_LEAVE, sizeof(PS_LEAVE) - 1);
        tcsetattr(v->tty, TCSAFLUSH, &v->saved);
    }
    if (v->tty >= 0)
        close(v->tty);
    free(v->frame);
    ps_player_free(&v->player);
    ps_ops_free(&v->ops);
    ps_state_destroy(v->state);
    if (status != 0)
        kit_putstr_fd("Error\n", 2);
    return status;
}

static int update_size(viewer *v)
{
    struct winsize ws;
    int rows = 24;
    int cols = 80;
    char *frame;

    if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
        rows = ws.ws_row;
        cols = ws.ws_col;
    }
    if (v->frame != NULL && rows == v->rows && cols == v->cols)
        return 1;
    frame = malloc(ps_render_size(rows, cols));
    if (frame == NULL)
        return 0;
    free(v->frame);
    v->frame = frame;
    v->rows = rows;
    v->cols = cols;
    v->dirty = 1;
    return 1;
}

static int draw(viewer *v)
{
    ps_frame_info info;
    size_t len;

    info.op_name = NULL;
    if (v->player.step > 0)
        info.op_name = ps_op_name(v->ops.items[v->player.step - 1]);
    info.step = v->player.step;
    info.steps = v->ops.size;
    info.playing = v->playing;
    len = ps_render(v->state, &info, v->rows, v->cols, v->frame);
    v->dirty = 0;
    return write_all(1, v->frame, len);
}

static void handle_keys(viewer *v, const char *keys, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (keys[i] == 'q')
            v->quit = 1;
        else if (keys[i] == ' ')
            v->playing = !v->playing;
        else if (keys[i] == '+' && v->speed < PS_SPEEDS - 1)
            v->speed++;
        else if (keys[i] == '-' && v->speed > 0)
            v->speed--;
        else if (keys[i] == '\x1b' && i + 2 < n && keys[i + 1] == '[') {
            if (keys[i + 2] == 'C')
                ps_player_forward(&v->player);
            else if (keys[i + 2] == 'D')
                ps_player_back(&v->player);
            i += 2;
        }
        v->dirty = 1;
    }
}

static int run(viewer *v)
{
    struct pollfd pfd;
    char keys[32];

    pfd.fd = v->tty;
    pfd.events = POLLIN;
    while (!v->quit && !g_interrupted) {
        int ready;
        ssize_t n;

        if (!update_size(v) || (v->dirty && !draw(v)))
            return 0;
        ready = poll(&pfd, 1, v->playing ? delay_ms(v->speed) : 100);
        if (ready < 0 && errno != EINTR)
            return 0;
        if (ready < 0)
            continue;
        if (ready == 0) {
            if (!v->playing)
                continue;
            if (!ps_player_forward(&v->player))
                v->playing = 0;
            v->dirty = 1;
            continue;
        }
        n = read(v->tty, keys, sizeof(keys));
        if (n < 0 && errno != EINTR)
            return 0;
        if (n == 0)
            v->quit = 1;
        if (n > 0)
            handle_keys(v, keys, (size_t)n);
    }
    return 1;
}

int main(int argc, char **argv)
{
    viewer v;
    struct sigaction sa;

    kit_memset(&v, 0, sizeof(v));
    v.tty = -1;
    v.speed = 4;
    if (argc < 2)
        return 0;
    v.state = ps_parse(argc - 1, argv + 1);
    if (v.state == NULL || !ps_normalize(&v.state->a) ||
        !ps_read_ops(0, &v.ops))
        return cleanup(&v, 1);
    if (!ps_player_init(&v.player, v.state, &v.ops) || !isatty(1))
        return cleanup(&v, 1);
    v.tty = open("/dev/tty", O_RDONLY);
    if (v.tty < 0)
        return cleanup(&v, 1);
    kit_memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigint;
    if (sigaction(SIGINT, &sa, NULL) != 0 || !enter_raw(&v))
        return cleanup(&v, 1);
    return cleanup(&v, run(&v) ? 0 : 1);
}
