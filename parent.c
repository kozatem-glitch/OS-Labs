#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <sys/wait.h>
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

int main()
{
    int pid = getpid();
    char shm1_name[64], shm2_name[64];
    char sem_w1_name[64], sem_r1_name[64];
    char sem_w2_name[64], sem_r2_name[64];

    snprintf(shm1_name, sizeof(shm1_name), "/shm1_%d", pid);
    snprintf(shm2_name, sizeof(shm2_name), "/shm2_%d", pid);
    snprintf(sem_w1_name, sizeof(sem_w1_name), "/sem_w1_%d", pid);
    snprintf(sem_r1_name, sizeof(sem_r1_name), "/sem_r1_%d", pid);
    snprintf(sem_w2_name, sizeof(sem_w2_name), "/sem_w2_%d", pid);
    snprintf(sem_r2_name, sizeof(sem_r2_name), "/sem_r2_%d", pid);

    int fd1 = shm_open(shm1_name, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd1 == -1)
    {
        error("shm1 open error\n");
    }
    ftruncate(fd1, SHM_SIZE);

    int fd2 = shm_open(shm2_name, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd2 == -1)
    {
        error("shm2 open error\n");
    }
    ftruncate(fd2, SHM_SIZE);

    sem_t *sem_w1 = sem_open(sem_w1_name, O_CREAT | O_TRUNC, 0600, 1);
    sem_t *sem_r1 = sem_open(sem_r1_name, O_CREAT | O_TRUNC, 0600, 0);
    sem_t *sem_w2 = sem_open(sem_w2_name, O_CREAT | O_TRUNC, 0600, 1);
    sem_t *sem_r2 = sem_open(sem_r2_name, O_CREAT | O_TRUNC, 0600, 0);

    int p1 = fork();
    if (p1 == 0)
    {
        char *args[] = {"child1", shm1_name, sem_w1_name, sem_r1_name,
                        shm2_name, sem_w2_name, sem_r2_name, 0};
        execv("./child1", args);
        error("child1 exec error\n");
    }

    int p2 = fork();
    if (p2 == 0)
    {
        char *args[] = {"child2", shm2_name, sem_w2_name, sem_r2_name, 0};
        execv("./child2", args);
        error("child2 exec error\n");
    }

    char *buf1 = mmap(0, SHM_SIZE, PROT_WRITE, MAP_SHARED, fd1, 0);
    char *buf2 = mmap(0, SHM_SIZE, PROT_READ, MAP_SHARED, fd2, 0);

    uint32_t *len1 = (uint32_t *)buf1;
    char *data1 = buf1 + HEADER_SIZE;
    uint32_t *len2 = (uint32_t *)buf2;
    char *data2 = buf2 + HEADER_SIZE;

    char buf[DATA_SIZE];
    int n;

    while ((n = read(0, buf, DATA_SIZE)) > 0)
    {
        sem_wait(sem_w1);
        *len1 = n;
        memcpy(data1, buf, n);
        sem_post(sem_r1);
    }

    sem_wait(sem_w1);
    *len1 = END_MARKER;
    sem_post(sem_r1);

    while (1)
    {
        sem_wait(sem_r2);
        if (*len2 == END_MARKER)
        {
            sem_post(sem_w2);
            break;
        }
        if (*len2 > 0)
        {
            write(1, data2, *len2);
        }
        sem_post(sem_w2);
    }

    waitpid(p1, 0, 0);
    waitpid(p2, 0, 0);

    munmap(buf1, SHM_SIZE);
    munmap(buf2, SHM_SIZE);
    close(fd1);
    close(fd2);
    sem_close(sem_w1);
    sem_close(sem_r1);
    sem_close(sem_w2);
    sem_close(sem_r2);
    sem_unlink(sem_w1_name);
    sem_unlink(sem_r1_name);
    sem_unlink(sem_w2_name);
    sem_unlink(sem_r2_name);
    shm_unlink(shm1_name);
    shm_unlink(shm2_name);

    return 0;
}