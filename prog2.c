#include <unistd.h>
#include <stdio.h>  
#include <dlfcn.h>   

float (*cos_derivative)(float, float) = NULL;
float (*e_ptr)(int) = NULL;
void *lib = NULL;   
int cur = 1;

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

int load_lib(char *path)
{
    lib = dlopen(path, RTLD_LAZY);
    if (lib == NULL) {
        my_write("ne udalos otkryt biblioteku ");
        my_write(path);
        my_write("\n");
        return -1;
    }
    cos_derivative = dlsym(lib, "cos_derivative");
    e_ptr = dlsym(lib, "e");
    if (cos_derivative == NULL || e_ptr == NULL) {
        my_write("ne nashel funkcii v biblioteke\n");
        dlclose(lib);
        lib = NULL;
        cos_derivative = NULL;
        e_ptr = NULL;
        return -1;
    }
    return 0;
}

void switch_lib(void)
{
    if (lib != NULL) 
    {
        dlclose(lib);
        lib = NULL;
    }
    if (cur == 1) 
    {
        cur = 2;
        if (load_lib("./lib_impl2.so") == 0)
        {
            my_write("perekluchilsya na realizaciyu 2\n");
        }
    } 
    else 
    {
        cur = 1;
        if (load_lib("./lib_impl1.so") == 0)
        {
            my_write("perekluchilsya na realizaciyu 1\n");
        }
    }
}

int main(void)
{
    char buf[256];
    char words[4][64];
    char out[128];
    int n, i, j, w, len, cmd, x;
    float a, dx, res;

    my_write("programma 2: biblioteki zagruzhayutsya vo vremya raboty\n");
    my_write("komandy: 0 pereklyuchit | 1 a dx | 2 x | vyhod: ctrl+D\n");

    if (load_lib("./lib_impl1.so") != 0)
    {
        return 1;
    }
    my_write("zagruzhena realizaciya 1\n");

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
        for (i = 0; i <= n; i++) 
        {
            if (buf[i] == ' ' || buf[i] == '\n' || buf[i] == 0) 
            {
                if (j > 0) 
                {
                    words[w][j] = 0;
                    w++;
                    j = 0;
                }
            } 
            else if (j < 63) 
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

        if (cmd == 0) 
        {
            switch_lib();
        } 
        else if (cmd == 1 && w >= 3) 
        {
            if (lib == NULL) 
            {
                my_write("biblioteka ne zagruzhena\n");
            } else 
            {
                a = my_atof(words[1]);
                dx = my_atof(words[2]);
                res = cos_derivative(a, dx);
                len = snprintf(out, 128, "cos_derivative(%f, %f) = %f\n", a, dx, res);
                write(1, out, len);
            }
        } 
        else if (cmd == 2 && w >= 2) 
        {
            if (lib == NULL) 
            {
                my_write("biblioteka ne zagruzhena\n");
            } 
            else 
            {
                x = my_atoi(words[1]);
                res = e_ptr(x);
                len = snprintf(out, 128, "e(%d) = %f\n", x, res);
                write(1, out, len);
            }
        } 
        else 
        {
            my_write("neizvestnaya komanda ili malo argumentov\n");
        }
    }

    if (lib != NULL)
    {
        dlclose(lib);
    }
    return 0;
}