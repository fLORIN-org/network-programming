
#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <exception>

#include "platform.hpp"

std::atomic<bool> running{true};
std::mutex consoleMutex;

void print(const std::string& message)
{
    std::lock_guard<std::mutex> lock(consoleMutex);
    std::cout << message << std::endl;
}

void receiveLoop(socket_t sock)
{
    char buffer[1024];
    std::string pending;

    while (running)
    {
        auto bytes = recvSome(
            sock, buffer, sizeof(buffer));

        if (bytes < 0 && wasInterrupted())
            continue;

        if (bytes <= 0)
        {
            if (running.exchange(false))
            {
                print("Server disconnected. Press Enter to exit.");
            }

            break;
        }

        pending.append(
            buffer,
            static_cast<std::size_t>(bytes));

        std::size_t position;

        while ((position = pending.find('\n'))
               != std::string::npos)
        {
            std::string message =
                pending.substr(0, position);

            pending.erase(0, position + 1);

            print(message);
        }

        if (pending.size() >
            MAX_MESSAGE_SIZE + MAX_NAME_SIZE + 32)
        {
            running = false;
            print("Invalid server message. Press Enter to exit.");
            break;
        }
    }
}

int main()
{
    try
    {
        NetInit network;

        std::cout << "Multiplayer TCP Chat\n\n";
        std::cout << "1 - Multithreaded server\n";
        std::cout << "2 - Polling server\n";

        std::string mode;
        std::uint16_t port;

        while (true)
        {
            std::cout << "Select server: ";

            if (!std::getline(std::cin, mode))
                return 0;

            if (mode == "1")
            {
                port = THREADS_PORT;
                break;
            }

            if (mode == "2")
            {
                port = POLL_PORT;
                break;
            }

            std::cout << "Invalid choice\n";
        }

        std::string name;

        while (true)
        {
            std::cout << "Enter your name: ";

            if (!std::getline(std::cin, name))
                return 0;

            if (!name.empty() &&
                name.size() <= MAX_NAME_SIZE &&
                name != ".exit")
            {
                break;
            }

            std::cout << "Invalid name\n";
        }

        socket_t sock =
            socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (sock == INVALID_SOCKET)
        {
            print("Socket error: " + lastError());
            return 1;
        }

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        inet_pton(
            AF_INET,
            "127.0.0.1",
            &address.sin_addr);

        if (connect(
                sock,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) != 0)
        {
            print("Connection failed: " + lastError());

            closeSocket(sock);
            return 1;
        }

        if (!sendAll(sock, name + "\n"))
        {
            print("Could not send username");

            closeSocket(sock);
            return 1;
        }

        print("Connected to 127.0.0.1:" +
              std::to_string(port));

        print("Welcome, " + name + "!");
        print("Type messages or .exit to disconnect");

        std::thread receiver;

        try
        {
            receiver = std::thread(receiveLoop, sock);
        }
        catch (...)
        {
            closeSocket(sock);
            throw;
        }

        std::string message;

        while (running)
        {
            if (!std::getline(std::cin, message))
                message = ".exit";

            if (!running)
                break;

            if (message.empty())
                continue;

            if (message.size() > MAX_MESSAGE_SIZE)
            {
                print("Message too long");
                continue;
            }

            if (!sendAll(sock, message + "\n"))
            {
                print("Send failed");
                break;
            }

            if (message == ".exit")
                break;
        }

        running = false;

        shutdownSocket(sock);

        receiver.join();

        closeSocket(sock);

        print("Disconnected");
    }
    catch (const std::exception& e)
    {
        std::cerr << "Client error: "
                  << e.what() << '\n';

        return 1;
    }

    return 0;
}
