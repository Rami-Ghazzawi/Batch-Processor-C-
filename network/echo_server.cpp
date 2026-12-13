#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <netinet/in.h>
#include <cerrno>

bool send_all(int fd, const char *buf, size_t len)
{
    size_t sent = 0;

    while (sent < len)
    {
        ssize_t n = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);

        if (n < 0)
        {
            if (errno == EINTR)
                continue;

            return false;
        }

        if (n == 0)
            return false;

        sent += n;
    }

    return true;
}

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
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // 3. Allow port reuse
    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    // 4. Bind socket to address and port
    if (bind(server_fd, (sockaddr *)&server_addr, sizeof(server_addr)) < 0)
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

    std::cout << "Echo server listening on port 5000...\n";

    // 6. Accept client connections
    while (true)
    {
        int client_fd = accept(server_fd, nullptr, nullptr);

        if (client_fd < 0)
        {
            if (errno == EINTR)
                continue;

            perror("accept");
            continue;
        }

        std::cout << "Client connected.\n";

        char buffer[1024];

        // 7. Receive and echo client messages
        while (true)
        {
            ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);

            if (n < 0)
            {
                if (errno == EINTR)
                    continue;

                perror("recv");
                break;
            }

            if (n == 0)
            {
                std::cout << "Client disconnected.\n";
                break;
            }

            std::cout << "Received: "
                      << std::string(buffer, n) << '\n';

            if (!send_all(client_fd, buffer, n))
            {
                std::cerr << "Failed to send response.\n";
                break;
            }
        }

        close(client_fd);
    }

    close(server_fd);

    return 0;
}