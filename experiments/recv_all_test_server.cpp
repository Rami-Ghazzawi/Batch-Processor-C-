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

            perror("send");
            return false;
        }

        if (n == 0)
            return false;

        sent += n;
    }

    return true;
}
bool recv_all(int fd, char *buf, size_t len)
{
    size_t recived = 0;
    while (recived < len)
    {
        ssize_t n = recv(fd, buf + recived, len - recived, 0);
        std::cerr << "recv returned " << n << std::endl;
        if (n == 0)
            return false;
        else if (n < 0)
        {
            if (errno == EINTR)
                continue;
            perror("recv");
            return false;
        }
        recived += n;
    }
    return true;
}
int main()
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    int opt_result = setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    if (opt_result == -1)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);

    int ip_result = inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (ip_result != 1)
    {
        if (ip_result == 0)
            std::cerr << "Invalid IP address\n";
        else
            perror("inet_pton");

        close(server_fd);
        return 1;
    }

    int bind_result = bind(server_fd, (sockaddr *)&addr, sizeof(addr));
    if (bind_result == -1)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    std::cout << "Socket bound successfully!" << std::endl;

    int listen_result = listen(server_fd, 16);
    if (listen_result == -1)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "Listening on port 5000..." << std::endl;

    int client_fd = accept(server_fd, nullptr, nullptr);
    if (client_fd == -1)
    {
        perror("accept");
        close(server_fd);
        return 1;
    }

    std::cout << "Client accepted!" << std::endl;

    std::cout << "Server FD: " << server_fd << std::endl;
    std::cout << "Client FD: " << client_fd << std::endl;

    char buf[8];
    if (recv_all(client_fd, buf, 8))
    {
        std::cerr << "got exactly 8 bytes: ";
        std::cerr.write(buf, 8);
        std::cerr << "\n";
    }
    else
    {
        std::cerr << "client closed early\n";
    }

    close(client_fd);
    std::cerr << "client closed\n";
    close(server_fd);
}
