
#include <iostream>
#include <string>
#include <cmath>
#include <exception>

#include "Ticket.hpp"
#include "net/TcpClient.hpp"
#include "net/Console.hpp"
#include "net/Protocol.hpp"

namespace
{
    std::string askLine(
        const std::string& prompt,
        std::size_t maxLength)
    {
        while (true)
        {
            std::cout << prompt;

            std::string input;

            if (!std::getline(std::cin, input))
                throw std::runtime_error("Input closed");

            if (!input.empty() &&
                input.size() <= maxLength)
            {
                return input;
            }

            std::cout << "Invalid input length. Try again.\n";
        }
    }

    Priority askPriority()
    {
        while (true)
        {
            std::cout << "\n1 - Low\n";
            std::cout << "2 - Medium\n";
            std::cout << "3 - High\n";

            std::string input =
                askLine("Priority: ", 10);

            if (input == "1")
                return Priority::Low;

            if (input == "2")
                return Priority::Medium;

            if (input == "3")
                return Priority::High;

            std::cout << "Invalid priority\n";
        }
    }

    double askHours()
    {
        while (true)
        {
            std::string input = askLine(
                "Time to fix, hours (e.g. 2.5): ", 64);

            for (char& symbol : input)
            {
                if (symbol == ',')
                    symbol = '.';
            }

            try
            {
                std::size_t parsed = 0;

                double hours = std::stod(input, &parsed);

                if (parsed == input.size() &&
                    std::isfinite(hours) &&
                    hours > 0)
                {
                    return hours;
                }
            }
            catch (const std::exception&)
            {
            }

            std::cout << "Enter a positive number\n";
        }
    }
}

int main()
{
    net::setupConsole();

    try
    {
        std::cout << "Support ticket client\n\n";

        Ticket ticket;

        ticket.applicant =
            askLine("Applicant name: ", 256);

        ticket.description =
            askLine("Problem description: ", 4096);

        ticket.priority = askPriority();
        ticket.hours = askHours();

        std::cout << "\nYour ticket:\n";
        std::cout << ticket.toText();

        net::TcpClient client;

        client.connect("127.0.0.1", 12347);

        net::sendLine(client, ticket.serialize());

        std::string response;

        if (!net::receiveLine(client, response))
        {
            std::cerr << "No response from server\n";
            return 1;
        }

        std::cout << "\nServer: " << response << '\n';

        return response.starts_with("OK:") ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: "
                  << e.what() << '\n';

        return 1;
    }
}
