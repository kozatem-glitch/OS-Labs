#include "common.h"
#include <sys/select.h>
#include <signal.h>

static volatile int stop = 0;

static void on_signal(int sig)
{
    (void)sig;
    stop = 1;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        err("Usage: client <name>\n");
        return 1;
    }
    if (argv[1][0] == '\0')
    {
        err("Name is empty\n");
        return 1;
    }
    if (strlen(argv[1]) >= MAX_NAME)
    {
        err("Name is too long\n");
        return 1;
    }
    if (strchr(argv[1], ' ') != NULL)
    {
        err("Name must not contain spaces\n");
        return 1;
    }
    char *cr = strchr(argv[1], '\r');
    if (cr != NULL)
    {
        *cr = '\0';
    }

    Shared *sh = shm_open_map(0);
    if (sh == NULL)
    {
        err("Can't connect: run server first\n");
        return 1;
    }

    int slot = shm_join(sh, argv[1]);
    if (slot == -2)
    {
        err("Name is already taken\n");
        munmap(sh, sizeof(Shared));
        return 1;
    }
    if (slot < 0)
    {
        err("No free slots\n");
        munmap(sh, sizeof(Shared));
        return 1;
    }

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    char hello[256];
    int len = 0;
    buf_add_str(hello, &len, "You are \"");
    buf_add_str(hello, &len, argv[1]);
    buf_add_str(hello, &len, "\". Commands: /msg <name> <text>, /search <string>, /quit\n");
    out_buf(hello, len);
    out("History:\n");
    uint64_t seen = shm_print_from(sh, 0, argv[1]);
    char line[MAX_MSG_TEXT + MAX_NAME + 16];

    while (!stop)
    {
        if (sh->server_pid != 0 && kill(sh->server_pid, 0) != 0)
        {
            out("Server is gone, exiting\n");
            break;
        }

        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = POLL_USEC;

        if (select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv) > 0)
        {
            if (read_line(line, sizeof line) < 0)
            {
                break;
            }
            if (line[0] == '\0')
            {
                continue;
            }
            if (strcmp(line, "/quit") == 0)
            {
                break;
            }
            else if (strncmp(line, "/search ", 8) == 0)
            {
                shm_search(sh, line + 8, argv[1]);
            }
            else if (strncmp(line, "/msg ", 5) == 0)
            {
                char *to = line + 5;
                char *text = strchr(to, ' ');
                if (text == NULL)
                {
                    out("Usage: /msg <name> <text>\n");
                }
                else
                {
                    *text = '\0';
                    text++;
                    if (to[0] == '\0' || text[0] == '\0')
                    {
                        out("Usage: /msg <name> <text>\n");
                    }
                    else if (!shm_send(sh, argv[1], to, text))
                    {
                        out("History is full\n");
                    }
                }
            }
            else if (!shm_send(sh, argv[1], "", line))
            {
                out("History is full\n");
            }
        }

        seen = shm_print_from(sh, seen, argv[1]);
    }

    shm_leave(sh, slot);
    munmap(sh, sizeof(Shared));
    out("You quit the chat\n");
    return 0;
}
