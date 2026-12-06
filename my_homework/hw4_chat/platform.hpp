
#pragma once

#include <cstddef>
#include <cstdint>
#include <cerrno>
#include <cstring>
#include <string>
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
#include <windows.h>

using socket_t = SOCKET;
using poll_t = WSAPOLLFD;

struct NetInit
{
    NetInit()
    {
        WSADATA data{};

        int result = WSAStartup(
            MAKEWORD(2, 2), &data);

        if (result != 0)
        {
            throw std::runtime_error(
                "WSAStartup failed: " +
                std::to_string(result));
        }

        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }

    ~NetInit()
    {
        WSACleanup();
    }

    NetInit(const NetInit&) = delete;
    NetInit& operator=(const NetInit&) = delete;
};

inline int pollSockets(poll_t* fds, std::size_t count)
{
    return WSAPoll(
        fds, static_cast<ULONG>(count), -1);
}

inline void closeSocket(socket_t sock)
{
    closesocket(sock);
}

inline void shutdownSocket(socket_t sock)
{
    shutdown(sock, SD_BOTH);
}

inline std::string lastError()
{
    return "WSA error " +
           std::to_string(WSAGetLastError());
}

inline bool wasInterrupted()
{
    return WSAGetLastError() == WSAEINTR;
}

inline void setReuseAddr(socket_t) {}

inline long long recvSome(
    socket_t sock, char* buffer, std::size_t size)
{
    return ::recv(
        sock, buffer, static_cast<int>(size), 0);
}

inline long long sendSome(
    socket_t sock, const char* buffer, std::size_t size)
{
    return ::send(
        sock, buffer, static_cast<int>(size), 0);
}

#else

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>

using socket_t = int;
using poll_t = pollfd;

constexpr socket_t INVALID_SOCKET = -1;

struct NetInit {};

inline int pollSockets(poll_t* fds, std::size_t count)
{
    return poll(fds, count, -1);
}

inline void closeSocket(socket_t sock)
{
    ::close(sock);
}

inline void shutdownSocket(socket_t sock)
{
    shutdown(sock, SHUT_RDWR);
}

inline std::string lastError()
{
    return std::strerror(errno);
}

inline bool wasInterrupted()
{
    return errno == EINTR;
}

inline void setReuseAddr(socket_t sock)
{
    int option = 1;

    setsockopt(
        sock, SOL_SOCKET, SO_REUSEADDR,
        &option, sizeof(option));
}

inline long long recvSome(
    socket_t sock, char* buffer, std::size_t size)
{
    return ::recv(sock, buffer, size, 0);
}

inline long long sendSome(
    socket_t sock, const char* buffer, std::size_t size)
{
    return ::send(sock, buffer, size, MSG_NOSIGNAL);
}

#endif

inline constexpr std::size_t MAX_NAME_SIZE = 64;
inline constexpr std::size_t MAX_MESSAGE_SIZE = 4096;

inline constexpr std::uint16_t THREADS_PORT = 12348;
inline constexpr std::uint16_t POLL_PORT = 12349;

inline bool sendAll(
    socket_t sock, const std::string& data)
{
    std::size_t sent = 0;

    while (sent < data.size())
    {
        std::size_t chunk = data.size() - sent;

        if (chunk > 65536)
            chunk = 65536;

        auto result = sendSome(
            sock, data.data() + sent, chunk);

        if (result < 0 && wasInterrupted())
            continue;

        if (result <= 0)
            return false;

        sent += static_cast<std::size_t>(result);
    }

    return true;
}
