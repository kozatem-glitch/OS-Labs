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
    return (my_cos(a + dx) - my_cos(a - dx)) / (2 * dx);
}

float e(int x)
{
    float sum;
    float fact;
    int n;

    if (x < 0)
    {
        return 0;
    }

    sum = 0;
    fact = 1;
    for (n = 0; n <= x; n++) 
    {
        if (n >= 1)
        {
            fact = fact * n;  
        } 
        sum = sum + 1 / fact;
    }
    return sum;
}