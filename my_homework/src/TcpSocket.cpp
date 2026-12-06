
#include "net/TcpSocket.hpp"
#include "net/Console.hpp"

#include <algorithm>
#include <limits>
#include <cerrno>
#include <cstring>
#include <stdexcept>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using native_socket = SOCKET;

static constexpr int kSendFlags = 0;

static std::string lastError()
{
    return "WSA error " + std::to_string(WSAGetLastError());
}

static void closeNative(native_socket sock)
{
    closesocket(sock);
}

namespace
{
    class WinsockInit
    {
    public:
        WinsockInit()
        {
            WSADATA data{};

            int result = WSAStartup(MAKEWORD(2, 2), &data);

            if (result != 0)
                throw std::runtime_error(
                    "WSAStartup failed: " + std::to_string(result));
        }

        ~WinsockInit()
        {
            WSACleanup();
        }
    };

    void ensureInit()
    {
        static WinsockInit init;
    }
}

#else

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using native_socket = int;

static constexpr native_socket INVALID_SOCKET = -1;
static constexpr int kSendFlags = MSG_NOSIGNAL;

static std::string lastError()
{
    return std::strerror(errno);
}

static void closeNative(native_socket sock)
{
    ::close(sock);
}

namespace
{
    void ensureInit() {}
}

#endif

namespace net
{
    namespace
    {
        constexpr std::intptr_t kInvalid = -1;

        native_socket toNative(std::intptr_t handle)
        {
            return static_cast<native_socket>(handle);
        }

        sockaddr_in makeAddress(
            const std::string& ip,
            std::uint16_t port)
        {
            sockaddr_in address{};

            address.sin_family = AF_INET;
            address.sin_port = htons(port);

            if (inet_pton(AF_INET, ip.c_str(),
                          &address.sin_addr) != 1)
            {
                throw std::runtime_error(
                    "Invalid IP address: " + ip);
            }

            return address;
        }
    }

    TcpSocket::TcpSocket() : handle_(kInvalid)
    {
        ensureInit();

        native_socket sock =
            ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (sock == INVALID_SOCKET)
        {
            throw std::runtime_error(
                "Socket creation failed: " + lastError());
        }

        handle_ = static_cast<std::intptr_t>(sock);
    }

    TcpSocket::TcpSocket(std::intptr_t handle, bool)
        : handle_(handle)
    {
    }

    TcpSocket::~TcpSocket()
    {
        close();
    }

    TcpSocket::TcpSocket(TcpSocket&& other) noexcept
        : handle_(other.handle_)
    {
        other.handle_ = kInvalid;
    }

    TcpSocket& TcpSocket::operator=(
        TcpSocket&& other) noexcept
    {
        if (this != &other)
        {
            close();

            handle_ = other.handle_;
            other.handle_ = kInvalid;
        }

        return *this;
    }

    void TcpSocket::connect(
        const std::string& address,
        std::uint16_t port)
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

        sockaddr_in addr = makeAddress(address, port);

        if (::connect(
                toNative(handle_),
                reinterpret_cast<sockaddr*>(&addr),
                sizeof(addr)) != 0)
        {
            throw std::runtime_error(
                "Connection failed: " + lastError());
        }
    }

    void TcpSocket::bind(
        const std::string& address,
        std::uint16_t port)
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

#ifndef _WIN32
        int option = 1;

        if (setsockopt(
                toNative(handle_),
                SOL_SOCKET,
                SO_REUSEADDR,
                &option,
                sizeof(option)) != 0)
        {
            throw std::runtime_error(
                "setsockopt failed: " + lastError());
        }
#endif

        sockaddr_in addr = makeAddress(address, port);

        if (::bind(
                toNative(handle_),
                reinterpret_cast<sockaddr*>(&addr),
                sizeof(addr)) != 0)
        {
            throw std::runtime_error(
                "Bind failed: " + lastError());
        }
    }

    void TcpSocket::listen(int backlog)
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

        if (::listen(toNative(handle_), backlog) != 0)
        {
            throw std::runtime_error(
                "Listen failed: " + lastError());
        }
    }

    TcpSocket TcpSocket::accept()
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

        native_socket client =
            ::accept(toNative(handle_), nullptr, nullptr);

        if (client == INVALID_SOCKET)
        {
            throw std::runtime_error(
                "Accept failed: " + lastError());
        }

        return TcpSocket(
            static_cast<std::intptr_t>(client), true);
    }

    void TcpSocket::send(const std::string& data)
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

        std::size_t sent = 0;

        while (sent < data.size())
        {
            std::size_t chunk = std::min(
                data.size() - sent,
                static_cast<std::size_t>(
                    std::numeric_limits<int>::max()));

            auto result = ::send(
                toNative(handle_),
                data.data() + sent,
                static_cast<int>(chunk),
                kSendFlags);

#ifndef _WIN32
            if (result < 0 && errno == EINTR)
                continue;
#endif

            if (result <= 0)
            {
                throw std::runtime_error(
                    "Send failed: " + lastError());
            }

            sent += static_cast<std::size_t>(result);
        }
    }

    std::string TcpSocket::receive(std::size_t maxSize)
    {
        if (!isValid())
            throw std::runtime_error("Invalid socket");

        if (maxSize == 0 ||
            maxSize > static_cast<std::size_t>(
                std::numeric_limits<int>::max()))
        {
            throw std::invalid_argument(
                "Invalid receive buffer size");
        }

        std::string buffer(maxSize, '\0');

        while (true)
        {
            auto result = ::recv(
                toNative(handle_),
                buffer.data(),
                static_cast<int>(maxSize),
                0);

#ifndef _WIN32
            if (result < 0 && errno == EINTR)
                continue;
#endif

            if (result < 0)
            {
                throw std::runtime_error(
                    "Receive failed: " + lastError());
            }

            buffer.resize(
                static_cast<std::size_t>(result));

            return buffer;
        }
    }

    bool TcpSocket::isValid() const
    {
        return handle_ != kInvalid;
    }

    void TcpSocket::close()
    {
        if (isValid())
        {
            closeNative(toNative(handle_));
            handle_ = kInvalid;
        }
    }

    void setupConsole()
    {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
#endif
    }
}
