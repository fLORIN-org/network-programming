
#pragma once

#include <iostream>
#include <string>
#include <cstdint>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>

using socket_t = SOCKET;

inline bool startup()
{
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

inline void cleanup()
{
    WSACleanup();
}

inline void close_socket(socket_t sock)
{
    closesocket(sock);
}

#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using socket_t = int;
constexpr socket_t INVALID_SOCKET = -1;

inline bool startup()
{
    return true;
}

inline void cleanup() {}

inline void close_socket(socket_t sock)
{
    close(sock);
}

#endif

inline bool send_message(socket_t sock,
                         const std::string& message)
{
    std::string data = message + "\n";
    std::size_t sent = 0;

    while (sent < data.size())
    {
#ifdef _WIN32
        auto result = send(
            sock, data.data() + sent,
            static_cast<int>(data.size() - sent), 0);
#else
        auto result = send(
            sock, data.data() + sent,
            data.size() - sent, MSG_NOSIGNAL);
#endif

        if (result <= 0)
            return false;

        sent += static_cast<std::size_t>(result);
    }

    return true;
}

inline bool receive_message(socket_t sock,
                            std::string& message)
{
    message.clear();
    char symbol;

    while (true)
    {
        auto result = recv(sock, &symbol, 1, 0);

        if (result <= 0)
            return false;

        if (symbol == '\n')
            return true;

        message += symbol;
    }
}
