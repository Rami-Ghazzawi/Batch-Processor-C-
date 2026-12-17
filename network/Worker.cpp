#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>

#include "protocol.hpp"
#include "compute.hpp"

int main()
{
    // 1. Create a TCP socket
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        perror("socket");
        return 1;
    }
    // 2. Configure Server
    sockaddr_in addr{};
    addr.sin_port = htons(5000);
    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1)
    {
        perror("inet_pton");
        close(fd);
        return 1;
    }
    if (connect(fd, (sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("connect");
        close(fd);
        return 1;
    }
    std::cerr << "Connected to a Coordinator!\n";
    std::string job;
    constexpr long long MAX_N = 100000000;
    while (recv_msg(fd, job))
    {
        int id{};
        long long n{};
        std::istringstream iss(job);
        if (!(iss >> id >> n))
        {
            std::cerr << "Invalid Format.\n";
            break;
        }
        if (id < 0)
        {
            std::cerr << "Invalid ID (ID must be +ve).\n";
            break;
        }
        if (n < 0 || n > MAX_N)
        {
            std::cerr << "Invalid job number: " << n << '\n';
            break;
        }
        std::string extra;
        if (iss >> extra)
        {
            std::cerr << "Invalid Format.\n";
            break;
        }
        std::cerr << "Processing job " << id
                  << " with n = " << n << '\n';
        long long result = count_primes(n);

        // prepare a response
        std::string response = std::to_string(id) + " " + std::to_string(result);
        // Send results
        if (!send_msg(fd, response))
        {
            std::cerr << "Failed to send a message!\n";
            break;
        }
        std::cerr << "Completed job " << id
                  << " | Result = " << result << '\n';
    }
    close(fd);
}