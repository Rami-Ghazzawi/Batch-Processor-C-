inline bool is_prime(long long k)
{
    if (k < 2)
        return false;

    for (long long d = 2; d <= k / d; d++)
    {
        if (k % d == 0)
            return false;
    }

    return true;
}
inline long long count_primes(long long n)
{
    long long counter = 0;

    for (long long i = 2; i < n; i++)
    {
        if (is_prime(i))
            counter++;
    }

    return counter;
}
