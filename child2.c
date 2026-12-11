#include <ctype.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SHM_SIZE 4096
#define HEADER_SIZE sizeof(uint32_t)
#define DATA_SIZE (SHM_SIZE - HEADER_SIZE)
#define END_MARKER UINT32_MAX

void error(char *msg)
{
    write(2, msg, strlen(msg));
    _exit(1);
}

int main(int argc, char *argv[])
{
    int fd2 = shm_open(argv[1], O_RDWR, 0);

    sem_t *sem_w2 = sem_open(argv[2], 0);
    sem_t *sem_r2 = sem_open(argv[3], 0);

    char *buf2 = mmap(0, SHM_SIZE, PROT_READ, MAP_SHARED, fd2, 0);

    uint32_t *len2 = (uint32_t *)buf2;
    char *data2 = buf2 + HEADER_SIZE;

    char buf[DATA_SIZE];
    int i, n, pos, w, written;
    int prev_space, is_space;

    while (1)
    {
        sem_wait(sem_r2);

        if (*len2 == END_MARKER)
        {
            sem_post(sem_w2);
            break;
        }

        n = *len2;
        memcpy(buf, data2, n);
        sem_post(sem_w2);

        prev_space = 0;
        pos = 0;
        for (i = 0; i < n; i++)
        {
            is_space = (buf[i] == ' ' || buf[i] == '\t' ||
                        buf[i] == '\n' || buf[i] == '\r');
            if (is_space)
            {
                if (!prev_space)
                {
                    buf[pos++] = buf[i];
                }
                prev_space = 1;
            }
            else
            {
                buf[pos++] = buf[i];
                prev_space = 0;
            }
        }

        written = 0;
        while (written < pos)
        {
            w = write(1, buf + written, pos - written);
            if (w <= 0)
            {
                error("write error\n");
            }
            written += w;
        }
    }

    munmap(buf2, SHM_SIZE);
    close(fd2);
    sem_close(sem_w2);
    sem_close(sem_r2);

    return 0;
}