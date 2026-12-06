
#include <iostream>
#include <string>
#include <cctype>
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
        std::cout << "Rock-Paper-Scissors\n";

        std::string address;

        std::cout
            << "Server address [127.0.0.1:12346]: ";

        if (!std::getline(std::cin, address))
            return 0;

        if (address.empty())
            address = "127.0.0.1:12346";

        auto colon = address.find(':');

        if (colon == std::string::npos)
            throw std::runtime_error("Invalid address");

        std::string ip = address.substr(0, colon);
        std::string portText = address.substr(colon + 1);

        std::size_t parsed = 0;
        int port = std::stoi(portText, &parsed);

        if (parsed != portText.size() ||
            port < 1 || port > 65535)
        {
            throw std::runtime_error("Invalid port");
        }

        char gesture = 0;

        while (true)
        {
            std::cout << "\nR - Rock\n";
            std::cout << "S - Scissors\n";
            std::cout << "P - Paper\n";
            std::cout << "Your choice: ";

            std::string input;

            if (!std::getline(std::cin, input))
                return 0;

            if (input == ".exit")
                return 0;

            if (input.size() == 1)
            {
                gesture = static_cast<char>(
                    std::toupper(
                        static_cast<unsigned char>(input[0])));

                if (gesture == 'R' ||
                    gesture == 'S' ||
                    gesture == 'P')
                {
                    break;
                }
            }

            std::cout << "Invalid choice. Try again.\n";
        }

        net::TcpClient client;

        client.connect(
            ip, static_cast<std::uint16_t>(port));

        net::sendLine(client, std::string(1, gesture));

        std::cout << "Waiting for the opponent...\n";

        std::string result;

        if (!net::receiveLine(client, result))
        {
            std::cout << "Server disconnected\n";
            return 1;
        }

        std::cout << "Result: " << result << '\n';
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: "
                  << e.what() << '\n';

        return 1;
    }

    return 0;
}
