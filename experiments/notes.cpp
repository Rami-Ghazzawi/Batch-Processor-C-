#include <iostream>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>

struct job
{
    int id;
    long long n;
};

class JobQueue
{
public:
    JobQueue(const JobQueue &) = delete;
    JobQueue &operator=(const JobQueue &) = delete;
    JobQueue() = default;

    bool push(job j)
    {
        std::unique_lock<std::mutex> lock(m_);
        if (closed_)
        {
            return false;
        }
        q_.push(j);
        cv_.notify_one();
        return true;
    }

    bool pop(job &out)
    {
        std::unique_lock<std::mutex> lock(m_);
        cv_.wait(lock, [&]()
                 { return !q_.empty() || closed_; });

        if (q_.empty() && closed_)
        {
            return false;
        }

        out = q_.front();
        q_.pop();
        return true;
    }

    void close()
    {
        std::lock_guard<std::mutex> lock(m_);
        closed_ = true;
        cv_.notify_all();
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    std::queue<job> q_;
    bool closed_ = false;
};
bool is_prime(long long k)
{
    if (k < 2)
        return false;

    for (long long d = 2; d * d <= k; d++)
    {
        if (k % d == 0)
            return false;
    }

    return true;
}

long long count_primes(long long n)
{
    long long counter = 0;

    for (long long i = 2; i < n; i++)
    {
        if (is_prime(i))
            counter++;
    }

    return counter;
}

int main()
{
    JobQueue queue;
    std::atomic<long long> total{0};
    std::vector<std::thread> workers;

    for (int i = 0; i < 3; i++)
    {
        workers.emplace_back([&]()
                             {
            job j;

            while (queue.pop(j))
            {
            total.fetch_add(count_primes(j.n));     
               } });
    }
    for (int i = 0; i < 100; i++)
    {
        queue.push(job{i, 1000});
    }

    queue.close();
    for (auto &t : workers)
    {
        t.join();
    }
    bool accepted = queue.push(job{101, 1000});

    if (!accepted)
    {
        std::cout << "Test passed: push rejected after close.\n";
    }
    else
    {
        std::cout << "Test failed: push accepted after close.\n";
    }
    std::cout << "Total: " << total.load() << '\n';
}
