static float my_cos(float x)
{
    float x2;
    float res;

    while (x > 3.14159f)
    {
        x = x - 6.28318f;
    }
    while (x < -3.14159f)
    {
        x = x + 6.28318f;
    }

    x2 = x * x;
    res = 1 - x2 / 2 + x2 * x2 / 24 - x2 * x2 * x2 / 720 + x2 * x2 * x2 * x2 / 40320 - x2 * x2 * x2 * x2 * x2 / 3628800;
    return res;
}

float cos_derivative(float a, float dx)
{
    return (my_cos(a + dx) - my_cos(a)) / dx;
}

float e(int x)
{
    float base;
    float res;
    int i;

    if (x <= 0)
    {
        return 0;
    }

    base = 1 + 1.0f / x;
    res = 1;
    for (i = 0; i < x; i++)
    {
        res = res * base;
    }
    return res;
}