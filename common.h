#ifndef COMMON_H
#define COMMON_H

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>

#define SHM_FILE_NAME "chat_shm.file"
#define SHM_MAGIC 0x4F534348u

#define MAX_CLIENTS 64
#define MAX_NAME 32
#define MAX_MSG_TEXT 1024
#define MAX_MSGS 65536
#define POLL_USEC 200000

typedef struct
{
    char name[MAX_NAME];
    char to[MAX_NAME];
    char text[MAX_MSG_TEXT];
    time_t ts;
} Message;

typedef struct
{
    uint32_t magic;
    pid_t server_pid;
    pthread_mutex_t mutex;
    uint64_t msg_count;
    char client_names[MAX_CLIENTS][MAX_NAME];
    Message messages[MAX_MSGS];
} Shared;

static inline void out_fd(int fd, const char *buf, int len)
{
    int done = 0;
    while (done < len)
    {
        ssize_t r = write(fd, buf + done, len - done);
        if (r <= 0)
        {
            break;
        }
        done += (int)r;
    }
}

static inline void out_buf(const char *buf, int len)
{
    out_fd(STDOUT_FILENO, buf, len);
}

static inline void out(const char *s)
{
    out_fd(STDOUT_FILENO, s, (int)strlen(s));
}

static inline void err(const char *s)
{
    out_fd(STDERR_FILENO, s, (int)strlen(s));
}

static inline void buf_add_char(char *buf, int *len, char c)
{
    buf[(*len)++] = c;
}

static inline void buf_add_str(char *buf, int *len, const char *s)
{
    while (*s != '\0')
    {
        buf[(*len)++] = *s;
        s++;
    }
}

static inline void buf_add_num(char *buf, int *len, long n)
{
    char tmp[32];
    int i = 0;
    if (n == 0)
    {
        tmp[i++] = '0';
    }
    while (n > 0)
    {
        tmp[i++] = (char)('0' + n % 10);
        n /= 10;
    }
    while (i > 0)
    {
        buf[(*len)++] = tmp[--i];
    }
}

static inline void buf_add_2dig(char *buf, int *len, int v)
{
    buf[(*len)++] = (char)('0' + v / 10);
    buf[(*len)++] = (char)('0' + v % 10);
}

static inline void copy_str(char *dst, const char *src, int size)
{
    int i = 0;
    while (i < size - 1 && src[i] != '\0')
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static inline int read_line(char *buf, int size)
{
    int len = 0;
    char c;
    for (;;)
    {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n <= 0)
        {
            if (len == 0)
            {
                return -1;
            }
            break;
        }
        if (c == '\n')
        {
            break;
        }
        if (c != '\r' && len < size - 1)
        {
            buf[len++] = c;
        }
    }
    buf[len] = '\0';
    return len;
}

static inline void shm_lock(Shared *sh)
{
    int rc = pthread_mutex_lock(&sh->mutex);
    if (rc == EOWNERDEAD)
    {
        pthread_mutex_consistent(&sh->mutex);
    }
}

static inline void shm_unlock(Shared *sh)
{
    pthread_mutex_unlock(&sh->mutex);
}

static inline void shm_print_msg(const Message *m)
{
    char buf[MAX_MSG_TEXT + MAX_NAME * 2 + 64];
    int len = 0;
    struct tm *t = localtime(&m->ts);
    buf_add_char(buf, &len, '[');
    buf_add_2dig(buf, &len, t->tm_hour);
    buf_add_char(buf, &len, ':');
    buf_add_2dig(buf, &len, t->tm_min);
    buf_add_char(buf, &len, ':');
    buf_add_2dig(buf, &len, t->tm_sec);
    buf_add_str(buf, &len, "] ");
    buf_add_str(buf, &len, m->name);
    if (m->to[0] != '\0')
    {
        buf_add_str(buf, &len, " -> ");
        buf_add_str(buf, &len, m->to);
    }
    buf_add_str(buf, &len, ": ");
    buf_add_str(buf, &len, m->text);
    buf_add_char(buf, &len, '\n');
    out_buf(buf, len);
}

static inline int shm_can_see(const Message *m, const char *me)
{
    if (me == NULL) return 1;
    if (m->to[0] == '\0') return 1;
    if (strcmp(m->to, me) == 0) return 1;
    if (strcmp(m->name, me) == 0) return 1;
    return 0;
}

static inline uint64_t shm_print_from(Shared *sh, uint64_t from, const char *me)
{
    shm_lock(sh);
    for (uint64_t i = from; i < sh->msg_count; i++)
    {
        if (shm_can_see(&sh->messages[i], me))
        {
            shm_print_msg(&sh->messages[i]);
        }
    }
    uint64_t n = sh->msg_count;
    shm_unlock(sh);
    return n;
}

static inline void shm_search(Shared *sh, const char *substr, const char *me)
{
    int found = 0;
    shm_lock(sh);
    for (uint64_t i = 0; i < sh->msg_count; i++)
    {
        const Message *m = &sh->messages[i];
        if (!shm_can_see(m, me))
        {
            continue;
        }
        if (strstr(m->text, substr) != NULL || strstr(m->name, substr) != NULL)
        {
            shm_print_msg(m);
            found++;
        }
    }
    shm_unlock(sh);
    if (found == 0)
    {
        out("Nothing found\n");
    }
}

static inline int shm_send(Shared *sh, const char *name, const char *to, const char *text)
{
    int ok = 0;
    if (strlen(text) >= MAX_MSG_TEXT)
    {
        out("Text is too long, it will be cut\n");
    }
    shm_lock(sh);
    if (sh->msg_count < MAX_MSGS)
    {
        Message *m = &sh->messages[sh->msg_count];
        copy_str(m->name, name, MAX_NAME);
        copy_str(m->to, to, MAX_NAME);
        copy_str(m->text, text, MAX_MSG_TEXT);
        m->ts = time(NULL);
        sh->msg_count++;
        ok = 1;
    }
    shm_unlock(sh);
    return ok;
}

static inline void shm_add_system(Shared *sh, const char *text)
{
    if (sh->msg_count < MAX_MSGS)
    {
        Message *m = &sh->messages[sh->msg_count];
        copy_str(m->name, "system", MAX_NAME);
        m->to[0] = '\0';
        copy_str(m->text, text, MAX_MSG_TEXT);
        m->ts = time(NULL);
        sh->msg_count++;
    }
}

static inline int shm_join(Shared *sh, const char *name)
{
    int slot = -1;
    shm_lock(sh);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (sh->client_names[i][0] != '\0' && strcmp(sh->client_names[i], name) == 0)
        {
            shm_unlock(sh);
            return -2;
        }
    }
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (sh->client_names[i][0] == '\0')
        {
            copy_str(sh->client_names[i], name, MAX_NAME);
            slot = i;
            break;
        }
    }
    if (slot >= 0)
    {
        char note[MAX_NAME + 32] = {0};
        int len = 0;
        buf_add_str(note, &len, name);
        buf_add_str(note, &len, " joined the chat");
        shm_add_system(sh, note);
    }
    shm_unlock(sh);
    return slot;
}

static inline void shm_leave(Shared *sh, int slot)
{
    if (slot < 0) return;
    shm_lock(sh);
    if (sh->client_names[slot][0] != '\0')
    {
        char note[MAX_NAME + 32] = {0};
        int len = 0;
        buf_add_str(note, &len, sh->client_names[slot]);
        buf_add_str(note, &len, " left the chat");
        shm_add_system(sh, note);
        sh->client_names[slot][0] = '\0';
    }
    shm_unlock(sh);
}

static inline void shm_print_clients(Shared *sh)
{
    shm_lock(sh);
    out("Clients:\n");
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (sh->client_names[i][0] != '\0')
        {
            char buf[MAX_NAME + 32];
            int len = 0;
            buf_add_str(buf, &len, "slot ");
            buf_add_num(buf, &len, i);
            buf_add_str(buf, &len, ": ");
            buf_add_str(buf, &len, sh->client_names[i]);
            buf_add_char(buf, &len, '\n');
            out_buf(buf, len);
        }
    }
    shm_unlock(sh);
}

static inline Shared *shm_open_map(int create)
{
    int fd = open(SHM_FILE_NAME, O_RDWR | (create ? O_CREAT : 0), 0666);
    if (fd < 0)
    {
        err("open failed\n");
        return NULL;
    }

    struct stat st;
    if (fstat(fd, &st) != 0)
    {
        err("fstat failed\n");
        close(fd);
        return NULL;
    }

    if (st.st_size < (off_t)sizeof(Shared))
    {
        if (!create)
        {
            err("Run server first\n");
            close(fd);
            return NULL;
        }
        if (ftruncate(fd, sizeof(Shared)) != 0)
        {
            err("ftruncate failed\n");
            close(fd);
            return NULL;
        }
    }

    Shared *sh = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (sh == MAP_FAILED)
    {
        err("mmap failed\n");
        close(fd);
        return NULL;
    }
    close(fd);

    if (sh->magic != SHM_MAGIC)
    {
        if (!create)
        {
            err("Bad shared file. Delete it and start server again\n");
            munmap(sh, sizeof(Shared));
            return NULL;
        }
        memset(sh, 0, sizeof(Shared));
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
        pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST);
        pthread_mutex_init(&sh->mutex, &attr);
        pthread_mutexattr_destroy(&attr);
        sh->magic = SHM_MAGIC;
    }
    return sh;
}

#endif