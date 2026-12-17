#pragma once

#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <string>
#include <cstdint>
#include <cstdio>

inline bool send_all(int fd, const char *buf, size_t len)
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

inline bool recv_all(int fd, char *buf, size_t len)
{
    size_t received = 0;

    while (received < len)
    {
        ssize_t n = recv(fd, buf + received, len - received, 0);

        if (n == 0)
            return false;

        if (n < 0)
        {
            if (errno == EINTR)
                continue;

            perror("recv");
            return false;
        }

        received += n;
    }

    return true;
}

inline constexpr uint32_t MAX_MESSAGE_SIZE = 1024 * 1024;

inline bool send_msg(int fd, const std::string &payload)
{
    if (payload.size() > MAX_MESSAGE_SIZE)
        return false;

    uint32_t size = static_cast<uint32_t>(payload.size());

    uint32_t len_net = htonl(size);

    if (!send_all(fd, reinterpret_cast<const char *>(&len_net),
                  sizeof(len_net)))
        return false;

    if (!send_all(fd, payload.data(), payload.size()))
        return false;

    return true;
}

inline bool recv_msg(int fd, std::string &out)
{
    uint32_t len;

    if (!recv_all(fd, reinterpret_cast<char *>(&len), sizeof(len)))
        return false;

    len = ntohl(len);

    if (len > MAX_MESSAGE_SIZE)
        return false;

    out.resize(len);

    if (!recv_all(fd, out.data(), len))
        return false;

    return true;
}