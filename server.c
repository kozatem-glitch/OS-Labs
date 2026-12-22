#include "common.h"
#include <sys/select.h>
#include <signal.h>

static volatile int stop = 0;

static void on_signal(int sig)
{
    (void)sig;
    stop = 1;
}

int main(void)
{
    Shared *sh = shm_open_map(1);
    if (sh == NULL)
    {
        return 1;
    }
    sh->server_pid = getpid();

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    char hello[256];
    int len = 0;
    buf_add_str(hello, &len, "Server running. Shared file: ");
    buf_add_str(hello, &len, SHM_FILE_NAME);
    buf_add_char(hello, &len, '\n');
    out_buf(hello, len);
    out("Commands: search <string>, dump, clients, quit\n");

    uint64_t seen = 0;
    char line[MAX_MSG_TEXT + MAX_NAME + 16];

    while (!stop)
    {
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

            if (strcmp(line, "quit") == 0)
            {
                break;
            }
            else if (strcmp(line, "dump") == 0)
            {
                out("History:\n");
                shm_print_from(sh, 0, NULL);
            }
            else if (strcmp(line, "clients") == 0)
            {
                shm_print_clients(sh);
            }
            else if (strncmp(line, "search ", 7) == 0)
            {
                shm_search(sh, line + 7, NULL);
            }
            else if (line[0] != '\0')
            {
                out("Unknown command. Available: search <string>, dump, clients, quit\n");
            }
        }

        seen = shm_print_from(sh, seen, NULL);
    }

    munmap(sh, sizeof(Shared));
    out("Server stopped. History is in " SHM_FILE_NAME "\n");
    return 0;
}
