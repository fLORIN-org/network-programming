
#include <iostream>
#include <string>
#include <exception>
#include <cctype>

#include "net/TcpServer.hpp"
#include "net/Console.hpp"
#include "net/Protocol.hpp"

namespace
{
    bool isGesture(char gesture)
    {
        return gesture == 'R' ||
               gesture == 'S' ||
               gesture == 'P';
    }

    bool beats(char first, char second)
    {
        return (first == 'R' && second == 'S') ||
               (first == 'S' && second == 'P') ||
               (first == 'P' && second == 'R');
    }

    std::string gestureName(char gesture)
    {
        switch (gesture)
        {
            case 'R': return "Rock";
            case 'S': return "Scissors";
            case 'P': return "Paper";
            default: return "Unknown";
        }
    }

    char readGesture(net::TcpSocket& player)
    {
        std::string message;

        if (!net::receiveLine(player, message))
            return '?';

        if (message.size() != 1)
            return '?';

        char gesture = static_cast<char>(
            std::toupper(
                static_cast<unsigned char>(message[0])));

        return isGesture(gesture) ? gesture : '?';
    }

    void sendResult(net::TcpSocket& player,
                    const std::string& result)
    {
        try
        {
            net::sendLine(player, result);
        }
        catch (const std::exception& e)
        {
            std::cerr << "Send error: "
                      << e.what() << '\n';
        }
    }
}

int main()
{
    net::setupConsole();

    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12346);

        std::cout << "Rock-Paper-Scissors server\n";
        std::cout << "Address: 127.0.0.1:12346\n";

        int gameNumber = 0;

        while (true)
        {
            std::cout << "\nWaiting for player 1...\n";

            net::TcpSocket player1 = server.accept();

            std::cout << "Player 1 connected\n";
            std::cout << "Waiting for player 2...\n";

            net::TcpSocket player2 = server.accept();

            std::cout << "Player 2 connected\n";

            try
            {
                ++gameNumber;

                std::cout << "Game #" << gameNumber
                          << " started\n";

                char first = readGesture(player1);
                char second = readGesture(player2);

                if (!isGesture(first) ||
                    !isGesture(second))
                {
                    sendResult(player1, "ERROR: Invalid gesture");
                    sendResult(player2, "ERROR: Invalid gesture");

                    std::cout << "Game cancelled\n";
                    continue;
                }

                std::string result1;
                std::string result2;

                if (first == second)
                {
                    result1 = "DRAW";
                    result2 = "DRAW";
                }
                else if (beats(first, second))
                {
                    result1 = "WIN";
                    result2 = "LOSE";
                }
                else
                {
                    result1 = "LOSE";
                    result2 = "WIN";
                }

                sendResult(
                    player1,
                    result1 + " | Opponent: " +
                    gestureName(second));

                sendResult(
                    player2,
                    result2 + " | Opponent: " +
                    gestureName(first));

                std::cout << "Player 1: "
                          << gestureName(first)
                          << " - " << result1 << '\n';

                std::cout << "Player 2: "
                          << gestureName(second)
                          << " - " << result2 << '\n';

                std::cout << "Game finished\n";
            }
            catch (const std::exception& e)
            {
                std::cerr << "Game error: "
                          << e.what() << '\n';

                sendResult(player1, "ERROR: Game cancelled");
                sendResult(player2, "ERROR: Game cancelled");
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
