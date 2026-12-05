#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>

typedef struct 
{
    double *input;
    double *output;
    int rows;
    int cols;
    int srows;
    int scols;
    int start_row;
    int end_row;
} ThreadArgs;

void *erosion (void* arg) 
{
    ThreadArgs *a = (ThreadArgs*)arg;
    int half_r = a->srows / 2;
    int half_c = a->scols / 2;
    double min;

    for (int i = a->start_row; i < a->end_row; i++) 
    {
        for (int j = 0; j < a->cols; j++) 
        {
            min = a->input[i * a->cols + j];
            
            for (int t = i - half_r; t <= i + half_r; t++) 
            {
                for (int l = j - half_c; l <= j + half_c; l++) 
                {
                    if (t >= 0 && t < a->rows && l >= 0 && l < a->cols) 
                    {
                        double v = a->input[t * a->cols + l];
                        if (v < min) 
                        {
                            min = v;
                        }
                    }
                }
            }
            a->output[i * a->cols + j] = min;
        }
    }
    return NULL;
}

void *dilatation(void *arg) 
{
    ThreadArgs *a = (ThreadArgs *)arg;
    int half_r = a->srows / 2;
    int half_c = a->scols / 2;

    for (int i = a->start_row; i < a->end_row; i++) 
    {
        for (int j = 0; j < a->cols; j++) 
        {
            double max = a->input[i * a->cols + j];
            
            for (int t = i - half_r; t <= i + half_r; t++) 
            {
                for (int l = j - half_c; l <= j + half_c; l++) 
                {
                    if (t >= 0 && t < a->rows && l >= 0 && l < a->cols) 
                    {
                        double v = a->input[t * a->cols + l];
                        if (v > max) 
                        {
                            max = v;
                        }
                    }
                }
            }
            a->output[i * a->cols + j] = max;
        }
    }
    return NULL;
}

void get_row_range(int rows, int n_threads, int t, int *start_row, int *end_row) 
{
    int base = rows / n_threads;
    int rem = rows % n_threads;
    
    *start_row = t * base + (t < rem ? t : rem);
    *end_row = *start_row + base + (t < rem ? 1 : 0);
}

void sequential(double *data, double *res_erosion, double *res_dilation, int rows, int cols, int k, int srows, int scols) 
{
    double *buf_in = malloc(rows * cols * sizeof(double));
    double *buf_out = malloc(rows * cols * sizeof(double));
    int half_r = srows / 2;
    int half_c = scols / 2;

    memcpy(buf_in, data, rows * cols * sizeof(double));
    for (int iter = 0; iter < k; iter++) 
    {
        for (int i = 0; i < rows; i++) 
        {
            for (int j = 0; j < cols; j++) 
            {
                double min = buf_in[i * cols + j];
                for (int t = i - half_r; t <= i + half_r; t++) 
                {
                    for (int l = j - half_c; l <= j + half_c; l++) 
                    {
                        if (t >= 0 && t < rows && l >= 0 && l < cols) 
                        {
                            double v = buf_in[t * cols + l];
                            if (v < min) min = v;
                        }
                    }
                }
                buf_out[i * cols + j] = min;
            }
        }

        double *tmp = buf_in;
        buf_in = buf_out;
        buf_out = tmp;
    }

    memcpy(res_erosion, buf_in, rows * cols * sizeof(double));
    memcpy(buf_in, data, rows * cols * sizeof(double));

    for (int iter = 0; iter < k; iter++) 
    {
        for (int i = 0; i < rows; i++) 
        {
            for (int j = 0; j < cols; j++) 
            {
                double max = buf_in[i * cols + j];
                for (int t = i - half_r; t <= i + half_r; t++) 
                {
                    for (int l = j - half_c; l <= j + half_c; l++) 
                    {
                        if (t >= 0 && t < rows && l >= 0 && l < cols) 
                        {
                            double v = buf_in[t * cols + l];
                            if (v > max)
                            {
                                max = v;
                            }
                        }
                    }
                }
                buf_out[i * cols + j] = max;
            }
        }
        double *tmp = buf_in;
        buf_in = buf_out;
        buf_out = tmp;
    }
    memcpy(res_dilation, buf_in, rows * cols * sizeof(double));

    free(buf_in);
    free(buf_out);
}

void parallel(double *data, double *res_erosion, double *res_dilation, int rows, int cols, int p, int k, int srows, int scols) 
{
    double *buf_in = malloc(rows * cols * sizeof(double));
    double *buf_out = malloc(rows * cols * sizeof(double));
    pthread_t *threads = malloc(p * sizeof(pthread_t));
    ThreadArgs *args = malloc(p * sizeof(ThreadArgs));

    memcpy(buf_in, data, rows * cols * sizeof(double));
    for (int iter = 0; iter < k; iter++) 
    {
        for (int t = 0; t < p; t++) 
        {
            get_row_range(rows, p, t, &args[t].start_row, &args[t].end_row);
            args[t].input = buf_in;
            args[t].output = buf_out;
            args[t].rows = rows;
            args[t].cols = cols;
            args[t].srows = srows;
            args[t].scols = scols;
            
            pthread_create(&threads[t], NULL, erosion, &args[t]);
        }

        for (int t = 0; t < p; t++) 
        {
            pthread_join(threads[t], NULL);
        }

        double *tmp = buf_in;
        buf_in = buf_out;
        buf_out = tmp;
    }

    memcpy(res_erosion, buf_in, rows * cols * sizeof(double));
    memcpy(buf_in, data, rows * cols * sizeof(double));

    for (int iter = 0; iter < k; iter++) 
    {
        for (int t = 0; t < p; t++) 
        {
            get_row_range(rows, p, t, &args[t].start_row, &args[t].end_row);
            args[t].input = buf_in;
            args[t].output = buf_out;
            args[t].rows = rows;
            args[t].cols = cols;
            args[t].srows = srows;
            args[t].scols = scols;
            
            pthread_create(&threads[t], NULL, dilatation, &args[t]);
        }
        for (int t = 0; t < p; t++) 
        {
            pthread_join(threads[t], NULL);
        }
        double *tmp = buf_in;
        buf_in = buf_out;
        buf_out = tmp;
    }
    memcpy(res_dilation, buf_in, rows * cols * sizeof(double));

    free(threads);
    free(args);
    free(buf_in);
    free(buf_out);
}

double get_time_ms(void) 
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

#define WRITE_STR(fd, s) ((void)write((fd), (s), sizeof(s) - 1))

int main(int argc, char **argv) 
{
    if (argc != 5) 
    {
        WRITE_STR(STDERR_FILENO, "Usage: ");
        write(STDERR_FILENO, argv[0], strlen(argv[0]));
        WRITE_STR(STDERR_FILENO, " <rows> <columns> <threads> <filter iterations>\n");
        return 1;
    }
    
    int rows = atoi(argv[1]);
    int cols = atoi(argv[2]);
    int p = atoi(argv[3]);
    int k = atoi(argv[4]);

    if (rows <= 0 || cols <= 0 || p <= 0 || k <= 0) 
    {
        WRITE_STR(STDERR_FILENO, "Invalid arguments\n");
        return 2;
    }

    int srows = 3, scols = 3;
    WRITE_STR(STDOUT_FILENO, "Default structure element 3x3\n1 - Continue, 0 - Change: ");
    
    char buf[16];
    ssize_t n = read(STDIN_FILENO, buf, sizeof(buf) - 1);
    if (n <= 0) 
    {
        return 3;
    }
    buf[n] = '\0';
    int flag = atoi(buf);
    
    if (flag == 0) 
    {
        WRITE_STR(STDOUT_FILENO, "Enter size of structure element (for example 5 5)\n");
        
        n = read(STDIN_FILENO, buf, sizeof(buf) - 1);
        if (n <= 0) 
        {
            return 3;
        }
        buf[n] = '\0';
        srows = atoi(buf);
        
        n = read(STDIN_FILENO, buf, sizeof(buf) - 1);
        if (n <= 0)
        {
            return 3;
        }
        buf[n] = '\0';
        scols = atoi(buf);
    } 
    else if (flag != 1) 
    {
        WRITE_STR(STDERR_FILENO, "Invalid operation\n");
        return 3;
    }

    if (srows % 2 == 0 || scols % 2 == 0) 
    {
        WRITE_STR(STDERR_FILENO, "Structure element must contain odd number of rows and columns\n");
        return 4;
    }

    double *data = malloc(rows * cols * sizeof(double));
    double *res_erosion = malloc(rows * cols * sizeof(double));
    double *res_dilation = malloc(rows * cols * sizeof(double));

    srand(42);
    for (int i = 0; i < rows * cols; i++) 
    {
        data[i] = (double)(rand() % 1000) / 100.0;
    }

    char msg[256];
    int len = snprintf(msg, sizeof(msg), "Matrix: %d x %d, K=%d, threads=%d, filter=%dx%d\n", rows, cols, k, p, srows, scols);
    write(STDOUT_FILENO, msg, len);

    double t_start = get_time_ms();

    if (p == 1) 
    {
        sequential(data, res_erosion, res_dilation, rows, cols, k, srows, scols);
    } 
    else 
    {
        parallel(data, res_erosion, res_dilation, rows, cols, p, k, srows, scols);
    }

    double t_end = get_time_ms();
    
    len = snprintf(msg, sizeof(msg), "Time: %.3f ms\n", t_end - t_start);
    write(STDOUT_FILENO, msg, len);
    
    double checksum_erosion = 0.0;
    double checksum_dilation = 0.0;
    for (int i = 0; i < rows * cols; i++) 
    {
        checksum_erosion += res_erosion[i];
        checksum_dilation += res_dilation[i];
    }

    len = snprintf(msg, sizeof(msg), "checksum_erosion = %.6f\n", checksum_erosion);
    write(STDOUT_FILENO, msg, len);

    len = snprintf(msg, sizeof(msg), "checksum_dilation = %.6f\n", checksum_dilation);
    write(STDOUT_FILENO, msg, len);

    free(data);
    free(res_erosion);
    free(res_dilation);
    return 0;
}
