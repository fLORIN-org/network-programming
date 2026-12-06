
#include <iostream>
#include <string>
#include <exception>
#include <stdexcept>

#include "net/TcpClient.hpp"
#include "net/Console.hpp"
#include "net/Protocol.hpp"

int main()
{
    net::setupConsole();

    try
    {
        std::string address;

        std::cout << "Enter server address [127.0.0.1:12345]: ";
        std::getline(std::cin, address);

        if (address.empty())
            address = "127.0.0.1:12345";

        auto colon = address.find(':');

        if (colon == std::string::npos)
            throw std::runtime_error("Invalid address format");

        std::string ip = address.substr(0, colon);
        std::string portText = address.substr(colon + 1);

        std::size_t parsed = 0;
        int port = std::stoi(portText, &parsed);

        if (parsed != portText.size() ||
            port < 1 || port > 65535)
        {
            throw std::runtime_error("Invalid port");
        }

        net::TcpClient client;

        client.connect(
            ip, static_cast<std::uint16_t>(port));

        std::cout << "Connected!\n";
        std::cout << "Type .exit to disconnect\n";

        std::string message;
        std::string answer;

        while (true)
        {
            std::cout << "You: ";

            if (!std::getline(std::cin, message))
                message = ".exit";

            if (message.size() > 65530)
            {
                std::cout << "Message too long\n";
                continue;
            }

            net::sendLine(client, message);

            if (message == ".exit")
                break;

            if (!net::receiveLine(client, answer))
            {
                std::cout << "Server disconnected\n";
                break;
            }

            std::cout << answer << '\n';
        }

        std::cout << "Connection closed\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
