#include <unistd.h>
#include <stdio.h>   

float cos_derivative(float a, float dx);
float e(int x);


void my_write(char *s)
{
    int i = 0;
    while (s[i] != 0)
    {
        i++;
    }
    write(1, s, i);
}

float my_atof(char *s)
{
    float res = 0;
    float frac = 0.1f;
    int sign = 1;
    int i = 0;

    if (s[i] == '-') 
    {
        sign = -1;
        i++;
    }
    while (s[i] >= '0' && s[i] <= '9') 
    {
        res = res * 10 + (s[i] - '0');
        i++;
    }
    if (s[i] == '.') 
    {
        i++;
        while (s[i] >= '0' && s[i] <= '9') 
        {
            res = res + (s[i] - '0') * frac;
            frac = frac * 0.1f;
            i++;
        }
    }
    return sign * res;
}

int my_atoi(char *s)
{
    int res = 0;
    int sign = 1;
    int i = 0;

    if (s[i] == '-') 
    {
        sign = -1;
        i++;
    }
    while (s[i] >= '0' && s[i] <= '9') 
    {
        res = res * 10 + (s[i] - '0');
        i++;
    }
    return sign * res;
}

int main(void)
{
    char buf[256];
    char words[4][64];
    char out[128];
    int n, i, j, w, len, cmd, x;
    float a, dx, res;

    my_write("programma 1: biblioteka polinkovana pri kompilyacii\n");
    my_write("komandy: 1 a dx | 2 x | vyhod: ctrl+D\n");

    while (1) 
    {
        my_write("> ");
        n = read(0, buf, 255);
        if (n <= 0)
        {
            break;
        }
        buf[n] = 0;

        w = 0;
        j = 0;
        for (i = 0; i <= n; i++) {
            if (buf[i] == ' ' || buf[i] == '\n' || buf[i] == 0) 
            {
                if (j > 0) 
                {
                    words[w][j] = 0;
                    w++;
                    j = 0;
                }
            } else if (j < 63) 
            {
                words[w][j] = buf[i];
                j++;
            }
        }
        if (w == 0)
        {
            continue;
        }

        cmd = words[0][0] - '0';

        if (cmd == 1 && w >= 3) 
        {
            a = my_atof(words[1]);
            dx = my_atof(words[2]);
            res = cos_derivative(a, dx);
            len = snprintf(out, 128, "cos_derivative(%f, %f) = %f\n", a, dx, res);
            write(1, out, len);
        } 
        else if (cmd == 2 && w >= 2) 
        {
            x = my_atoi(words[1]);
            res = e(x);
            len = snprintf(out, 128, "e(%d) = %f\n", x, res);
            write(1, out, len);
        } 
        else if (cmd == 0) 
        {
            my_write("programma 1 ne umet pereklyuchat biblioteku: ona polinkovana pri sborke\n");
        } 
        else 
        {
            my_write("neizvestnaya komanda ili malo argumentov\n");
        }
    }
    return 0;
}