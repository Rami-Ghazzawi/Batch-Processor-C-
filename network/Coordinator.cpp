#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <array>
#include <netinet/in.h>
#include <cerrno>
#include <string>
#include <sstream>

#include "protocol.hpp"

int main()
{
    // 1. Create TCP socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }

    // 2. Configure server address
    sockaddr_in server_addr{};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(5000);

    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) != 1)
    {
        std::cerr << "Invalid IP address.\n";
        close(server_fd);
        return 1;
    }

    // 3. Allow port reuse
    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    // 4. Bind socket to address and port
    if (bind(server_fd, (sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    // 5. Start listening
    if (listen(server_fd, 5) < 0)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "Coordinator listening on port 5000...\n";

    // 6. Accept one worker
    int worker_fd = accept(server_fd, nullptr, nullptr);

    if (worker_fd < 0)
    {
        perror("accept");
        close(server_fd);
        return 1;
    }

    std::cout << "Worker connected!\n";

    // 7. Define jobs
    std::array<std::string, 3> jobs = {
        "1 100",
        "2 100000",
        "3 200"};

    std::array<long long, 3> expected_counts = {
        26, 9592, 46};

    bool all_passed = true;

    // 8. Send jobs and receive results
    for (size_t i = 0; i < jobs.size(); i++)
    {
        const std::string &job = jobs[i];

        // Extract
        int id{};
        long long n{};
        std::string extra;

        std::istringstream job_stream(job);

        if (!(job_stream >> id >> n) ||
            (job_stream >> extra))
        {
            std::cerr << "Invalid job format.\n";
            all_passed = false;
            break;
        }

        // Send job
        if (!send_msg(worker_fd, job))
        {
            std::cerr << "Failed to send job.\n";
            all_passed = false;
            break;
        }

        // Receive reply
        std::string reply;

        if (!recv_msg(worker_fd, reply))
        {
            std::cerr << "Failed to receive reply.\n";
            all_passed = false;
            break;
        }

        // Parse the response
        int received_id{};
        long long result{};

        std::istringstream reply_stream(reply);

        if (!(reply_stream >> received_id >> result) ||
            (reply_stream >> extra) || result < 0)
        {
            std::cerr << "Invalid response format.\n";
            all_passed = false;
            break;
        }

        // Compare ID with the sent job ID
        if (received_id != id)
        {
            std::cerr << "Mismatched job ID in response.\n";
            all_passed = false;
            break;
        }

        // Print result
        std::cout << "Job " << received_id
                  << " " << result
                  << " primes found\n";

        // Self-check
        if (result != expected_counts[i])
        {
            std::cerr << "Incorrect result for job "
                      << received_id << ".\n";

            all_passed = false;
            break;
        }
    }

    // 9. Final verification
    if (all_passed)
    {
        std::cout << "\nAll jobs completed successfully!\n";
        std::cout << "Self-check passed.\n";
    }
    else
    {
        std::cerr << "\nSome jobs failed or produced incorrect results.\n";
        std::cerr << "Self-check failed.\n";
    }
    // 10. Cleanup
    close(worker_fd);
    close(server_fd);
    return 0;
}