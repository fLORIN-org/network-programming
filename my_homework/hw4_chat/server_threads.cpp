
#include <algorithm>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <exception>

#include "platform.hpp"

std::vector<socket_t> clients;

std::mutex clientsMutex;
std::mutex consoleMutex;

void print(const std::string& message)
{
    std::lock_guard<std::mutex> lock(consoleMutex);
    std::cout << message << std::endl;
}

void broadcast(socket_t sender,
               const std::string& message)
{
    std::lock_guard<std::mutex> lock(clientsMutex);

    for (socket_t client : clients)
    {
        if (client == sender)
            continue;

        if (!sendAll(client, message + "\n"))
        {
            shutdownSocket(client);
        }
    }
}

void handleClient(socket_t client)
{
    std::string name;
    std::string pending;

    char buffer[1024];

    bool running = true;

    try
    {
        while (running)
        {
            auto bytes = recvSome(
                client, buffer, sizeof(buffer));

            if (bytes < 0 && wasInterrupted())
                continue;

            if (bytes <= 0)
                break;

            pending.append(
                buffer,
                static_cast<std::size_t>(bytes));

            std::size_t position;

            while ((position = pending.find('\n'))
                   != std::string::npos)
            {
                std::string line =
                    pending.substr(0, position);

                pending.erase(0, position + 1);

                if (!line.empty() && line.back() == '\r')
                    line.pop_back();

                if (line == ".exit")
                {
                    running = false;
                    break;
                }

                if (name.empty())
                {
                    if (line.size() > MAX_NAME_SIZE)
                    {
                        running = false;
                        break;
                    }

                    name = line.empty()
                        ? "Anonymous" : line;

                    {
                        std::lock_guard<std::mutex>
                            lock(clientsMutex);

                        clients.push_back(client);
                    }

                    print("[" + name + " joined]");

                    broadcast(
                        client,
                        "[" + name + " joined]");
                }
                else
                {
                    if (line.size() > MAX_MESSAGE_SIZE)
                    {
                        running = false;
                        break;
                    }

                    if (line.empty())
                        continue;

                    std::string message =
                        name + ": " + line;

                    print(message);
                    broadcast(client, message);
                }
            }

            std::size_t limit = name.empty()
                ? MAX_NAME_SIZE : MAX_MESSAGE_SIZE;

            if (pending.size() > limit + 1)
                break;
        }
    }
    catch (const std::exception& e)
    {
        print("Client error: " +
              std::string(e.what()));
    }

    {
        std::lock_guard<std::mutex> lock(clientsMutex);

        clients.erase(
            std::remove(
                clients.begin(),
                clients.end(),
                client),
            clients.end());
    }

    shutdownSocket(client);
    closeSocket(client);

    if (!name.empty())
    {
        print("[" + name + " left]");

        broadcast(
            INVALID_SOCKET,
            "[" + name + " left]");
    }
}

int main()
{
    try
    {
        NetInit network;

        socket_t server =
            socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (server == INVALID_SOCKET)
        {
            print("Socket error: " + lastError());
            return 1;
        }

        setReuseAddr(server);

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(THREADS_PORT);

        inet_pton(
            AF_INET,
            "127.0.0.1",
            &address.sin_addr);

        if (bind(
                server,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) != 0)
        {
            print("Bind error: " + lastError());

            closeSocket(server);
            return 1;
        }

        if (listen(server, 16) != 0)
        {
            print("Listen error: " + lastError());

            closeSocket(server);
            return 1;
        }

        print("Multithreaded chat server");
        print("Address: 127.0.0.1:12348");
        print("Waiting for clients...");

        while (true)
        {
            socket_t client =
                accept(server, nullptr, nullptr);

            if (client == INVALID_SOCKET)
            {
                if (wasInterrupted())
                    continue;

                print("Accept error: " + lastError());
                continue;
            }

            try
            {
                std::thread(
                    handleClient, client).detach();
            }
            catch (const std::exception& e)
            {
                closeSocket(client);

                print("Thread error: " +
                      std::string(e.what()));
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Server error: "
                  << e.what() << '\n';

        return 1;
    }
}
