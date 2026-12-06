
#include <fstream>
#include <iostream>
#include <string>
#include <exception>

#include "Ticket.hpp"
#include "net/TcpServer.hpp"
#include "net/Console.hpp"
#include "net/Protocol.hpp"

int main()
{
    net::setupConsole();

    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12347);

        std::cout << "Support ticket server\n";
        std::cout << "Address: 127.0.0.1:12347\n";
        std::cout << "File: tickets.txt\n";

        int counter = 0;

        while (true)
        {
            std::cout << "\nWaiting for ticket...\n";

            net::TcpSocket client = server.accept();

            try
            {
                std::string data;

                if (!net::receiveLine(client, data))
                    continue;

                Ticket ticket = Ticket::deserialize(data);

                std::string text =
                    "=== Ticket #" +
                    std::to_string(counter + 1) +
                    " ===\n" +
                    ticket.toText() + "\n";

                std::ofstream file(
                    "tickets.txt", std::ios::app);

                if (!file)
                    throw std::runtime_error(
                        "Cannot open tickets.txt");

                file << text;
                file.close();

                if (!file)
                    throw std::runtime_error(
                        "Cannot save ticket");

                ++counter;

                std::cout << text << std::flush;

                net::sendLine(
                    client,
                    "OK: Ticket saved successfully");
            }
            catch (const std::exception& e)
            {
                std::cerr << "Ticket error: "
                          << e.what() << '\n';

                try
                {
                    net::sendLine(
                        client,
                        "ERROR: " + std::string(e.what()));
                }
                catch (const std::exception&)
                {
                    std::cerr << "Client disconnected\n";
                }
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
