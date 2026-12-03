#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <stdexcept>
#include <condition_variable>
#include <queue>
#include <mutex>

struct job
{
    int id;
    long long n;
    size_t index;
};

class JobQueue
{
public:
    JobQueue() = default;

    JobQueue(const JobQueue &) = delete;
    JobQueue &operator=(const JobQueue &) = delete;

    bool push(const job &j)
    {
        {
            std::lock_guard<std::mutex> lock(m_);

            if (closed_)
                return false;

            q_.push(j);
        }

        cv_.notify_one();
        return true;
    }

    bool pop(job &out)
    {
        std::unique_lock<std::mutex> lock(m_);

        cv_.wait(lock, [&]()
                 { return !q_.empty() || closed_; });

        if (q_.empty() && closed_)
            return false;

        out = q_.front(); // Copy the job to the output parameter
        q_.pop();         // Remove the job from the queue

        return true;
    }

    void close()
    {
        {
            std::lock_guard<std::mutex> lock(m_);
            closed_ = true; // Mark the queue as closed
        }

        cv_.notify_all();
    }

private:
    bool closed_ = false;

    std::queue<job> q_;
    std::mutex m_;
    std::condition_variable cv_;
};

// Function to check if a number is prime
bool is_prime(long long k)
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

// Function to count the number of prime numbers less than n (2 < n)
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

int main(int argc, char *argv[])
{
    // Reading Jobs
    std::ifstream file("jobs.txt");
    if (!file.is_open())
    {
        std::cerr << "Error Opening File!\n";
        return 1;
    }
    std::string line;
    std::vector<job> jobs;
    while (std::getline(file, line))
    {
        std::istringstream stt(line);

        job j{};
        std::string extra;

        if (!(stt >> j.id >> j.n) || (stt >> extra))
        {
            std::cerr << "Error Reading Line: "
                      << line << '\n';
            continue;
        }

        if (j.id < 0 || j.n < 0)
        {
            std::cerr << "Invalid Job: "
                      << line << '\n';
            continue;
        }

        j.index = jobs.size();
        jobs.push_back(j);
    }

    file.close();

    // Initialize JobQueue
    JobQueue queue;

    // Store individual results
    std::vector<long long> results(jobs.size(), 0);

    std::vector<std::thread> workers;

    // Start measuring execution time
    auto start = std::chrono::steady_clock::now();

    unsigned int thread_count = 0;
    if (argc == 1) // No command line argument provided
    {
        thread_count = std::thread::hardware_concurrency();

        if (thread_count == 0)
        {
            thread_count = 1;
        }
    }
    else if (argc == 2)
    {
        try
        {
            std::string input = argv[1];
            size_t pos;
            int value = std::stoi(input, &pos);
            if (pos != input.size() || value <= 0)
            {
                std::cerr << "Invalid Thread Count\n";
                return 1;
            }
            thread_count = static_cast<unsigned int>(value);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Invalid Thread Count\n";
            return 1;
        }
    }
    else
    {
        std::cerr << "Usage: ./batch_processor [thread_count]\n";
        return 1;
    }
    for (unsigned int t = 0; t < thread_count; t++)
    {
        workers.emplace_back([&]()
                             {
            job j;

            while (queue.pop(j))
            {
                results[j.index] = count_primes(j.n);
            } });
    }

    // Submit Jobs
    for (const auto &j : jobs)
    {
        queue.push(j);
    }

    // Close Queue
    queue.close();

    // Wait for all Workers
    for (auto &t : workers)
    {
        t.join();
    }

    // End measuring execution time
    auto end = std::chrono::steady_clock::now();

    // Printing Results
    for (size_t i = 0; i < jobs.size(); i++)
    {
        std::cout << "Job ID: " << jobs[i].id
                  << " | N: " << jobs[i].n
                  << " | Prime Count: " << results[i]
                  << '\n';
    }

    // Execution Time
    auto duration =
        std::chrono::duration<double>(end - start);

    std::cout << "\nExecution Time: "
              << duration.count()
              << " seconds\n";

    return 0;
}
