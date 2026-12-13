#include <iostream>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>
#include "protocol.hpp"

int main()
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        perror("socket");
        return 1;
    }
    sockaddr_in addr{};
    addr.sin_port = htonl(5000);
    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1)
    {
        perror("inet_pton");
        close(fd);
        return 1;
    }
    if (connect(fd, (sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("Connect");
        close(fd);
        return 1;
    }
    if (!send_msg(fd, "Hello"))
    {
        std::cerr << "Faild To send a Message!\n";
        return 1;
    }
    std::string reply;
    if (!recv_msg(fd, reply))
    {
        std::cerr << "Faild to receive reply\n";
        close(fd);
        return 1;
    }
    std::cout << "Server replied: " << reply << std::endl;
    close(fd);
    return 0;
}