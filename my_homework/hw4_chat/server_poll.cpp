#include <cstdint>
// ДЗ №4, часть 3: тот же чат без потоков, на опросе (poll).
// Закрытые дескрипторы сразу удаляются из массива.
#include <iostream>
#include <string>
#include <vector>

#include "platform.hpp"

struct ClientInfo
{
    std::string name;
    std::string pending;
};

int main()
{
    NetInit netInit;

    socket_t sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Could not create socket: " << lastError() << std::endl;
        return 1;
    }
    setReuseAddr(sock);

    uint16_t port = 12345;
    const char* ip = "127.0.0.1"; // для других компьютеров: "0.0.0.0"

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, ip, &address.sin_addr);

    if (bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(sockaddr_in)) != 0)
    {
        std::cerr << "Could not bind socket to address: " << lastError() << std::endl;
        closeSocket(sock);
        return 1;
    }

    if (listen(sock, 10) != 0)
    {
        std::cerr << "Could not listen socket: " << lastError() << std::endl;
        closeSocket(sock);
        return 1;
    }

    std::cout << "Started server (poll) on " << ip << ":" << port << "!" << std::endl;

    // fds[0] - слушающий сокет, fds[i] (i>=1) - клиент; info[i] - данные клиента fds[i]
    std::vector<poll_t> fds;
    std::vector<ClientInfo> info;
    poll_t listener{};
    listener.fd = sock;
    listener.events = POLLIN;
    fds.push_back(listener);
    info.push_back({});

    auto broadcast = [&](std::size_t senderIdx, const std::string& msg)
    {
        std::string out = msg + "\n";
        for (std::size_t j = 1; j < fds.size(); ++j)
            if (j != senderIdx)
                sendAll(fds[j].fd, out);
    };

    char buffer[1024];
    while (true)
    {
        if (pollSockets(fds.data(), fds.size()) < 0)
        {
            if (wasInterrupted()) continue;
            std::cerr << "poll error: " << lastError() << std::endl;
            break;
        }

        // с конца, чтобы безопасно удалять отключившихся
        for (std::size_t i = fds.size() - 1; i >= 1; --i)
        {
            if (!(fds[i].revents & (POLLIN | POLLHUP | POLLERR)))
                continue;

            long long bytes = recvSome(fds[i].fd, buffer, sizeof(buffer));
            if (bytes <= 0)
            {
                if (!info[i].name.empty())
                {
                    std::cout << "[" << info[i].name << " left]" << std::endl;
                    broadcast(i, "[" + info[i].name + " left]");
                }
                closeSocket(fds[i].fd);
                fds.erase(fds.begin() + static_cast<std::ptrdiff_t>(i));   // удаляем неиспользуемый дескриптор
                info.erase(info.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }

            ClientInfo& ci = info[i];
            ci.pending.append(buffer, static_cast<std::size_t>(bytes));

            std::size_t pos;
            while ((pos = ci.pending.find('\n')) != std::string::npos)
            {
                std::string line = ci.pending.substr(0, pos);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                ci.pending.erase(0, pos + 1);

                if (ci.name.empty())
                {
                    ci.name = line.empty() ? "Anonymous" : line;
                    std::cout << "[" << ci.name << " joined]" << std::endl;
                    broadcast(i, "[" + ci.name + " joined]");
                }
                else
                {
                    std::cout << ci.name << ": " << line << std::endl;
                    broadcast(i, ci.name + ": " + line);
                }
            }
        }

        // новое подключение (после клиентов, чтобы не сбить индексы)
        if (fds[0].revents & POLLIN)
        {
            socket_t client = accept(sock, nullptr, nullptr);
            if (client != INVALID_SOCKET)
            {
                poll_t p{};
                p.fd = client;
                p.events = POLLIN;
                fds.push_back(p);
                info.push_back({});
            }
        }
    }

    for (auto& p : fds) closeSocket(p.fd);
    return 0;
}

