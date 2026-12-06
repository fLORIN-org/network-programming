
#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <stdexcept>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

using socket_t = SOCKET;
using address_size_t = int;

class NetInit
{
public:
    NetInit()
    {
        WSADATA data{};

        int result = WSAStartup(
            MAKEWORD(2, 2), &data);

        if (result != 0)
            throw std::runtime_error(
                "WSAStartup failed");
    }

    ~NetInit()
    {
        WSACleanup();
    }

    NetInit(const NetInit&) = delete;
    NetInit& operator=(const NetInit&) = delete;
};

inline void closeSocket(socket_t sock)
{
    closesocket(sock);
}

#else

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using socket_t = int;
using address_size_t = socklen_t;

constexpr socket_t INVALID_SOCKET = -1;

struct NetInit {};

inline void closeSocket(socket_t sock)
{
    close(sock);
}

#endif

inline constexpr std::uint16_t SERVER_PORT = 12350;

inline bool sameAddress(
    const sockaddr_in& first,
    const sockaddr_in& second)
{
    return first.sin_family == second.sin_family &&
           first.sin_addr.s_addr ==
               second.sin_addr.s_addr &&
           first.sin_port == second.sin_port;
}

inline bool sendPacket(
    socket_t sock,
    const sockaddr_in& address,
    const std::string& message)
{
    if (message.size() > 1024)
        return false;

    auto result = sendto(
        sock,
        message.data(),
        static_cast<int>(message.size()),
        0,
        reinterpret_cast<const sockaddr*>(&address),
        sizeof(address));

    return result ==
        static_cast<int>(message.size());
}

inline bool receivePacket(
    socket_t sock,
    sockaddr_in& sender,
    std::string& message)
{
    char buffer[2048];

    address_size_t size = sizeof(sender);

    auto result = recvfrom(
        sock,
        buffer,
        sizeof(buffer),
        0,
        reinterpret_cast<sockaddr*>(&sender),
        &size);

    if (result <= 0 || result > 1024)
        return false;

    message.assign(
        buffer,
        static_cast<std::size_t>(result));

    return true;
}
