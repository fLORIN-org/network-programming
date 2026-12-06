
#include <iostream>
#include <string>
#include <array>
#include <exception>

#include "platform.hpp"
#include "Game.hpp"

struct Player
{
    sockaddr_in address{};
    bool connected = false;
    char symbol = '.';
};

int main()
{
    try
    {
        NetInit network;

        socket_t server =
            socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

        if (server == INVALID_SOCKET)
        {
            std::cerr << "Socket creation failed\n";
            return 1;
        }

        sockaddr_in address{};

        address.sin_family = AF_INET;
        address.sin_port = htons(SERVER_PORT);

        inet_pton(
            AF_INET,
            "127.0.0.1",
            &address.sin_addr);

        if (bind(
                server,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) != 0)
        {
            std::cerr << "Bind failed\n";
            closeSocket(server);
            return 1;
        }

        Game game;

        std::array<Player, 2> players{};

        players[0].symbol = 'X';
        players[1].symbol = 'O';

        int gameNumber = 1;

        auto bothConnected = [&]()
        {
            return players[0].connected &&
                   players[1].connected;
        };

        auto broadcast = [&](const std::string& message)
        {
            for (const auto& player : players)
            {
                if (player.connected)
                {
                    sendPacket(
                        server,
                        player.address,
                        message);
                }
            }
        };

        auto sendState = [&](const Player& player)
        {
            std::string state =
                "STATE " + game.serialize();

            if (!bothConnected())
            {
                state += " WAIT";
            }
            else if (game.winner() != '.')
            {
                state += " WIN ";
                state += game.winner();
            }
            else if (game.isDraw())
            {
                state += " DRAW";
            }
            else
            {
                state += " TURN ";
                state += game.currentTurn();
            }

            sendPacket(
                server,
                player.address,
                state);
        };

        auto broadcastState = [&]()
        {
            for (const auto& player : players)
            {
                if (player.connected)
                    sendState(player);
            }
        };

        std::cout << "UDP Tic-Tac-Toe server\n";
        std::cout << "Address: 127.0.0.1:12350\n";
        std::cout << "Waiting for players...\n";

        while (true)
        {
            sockaddr_in sender{};
            std::string message;

            if (!receivePacket(
                    server, sender, message))
            {
                continue;
            }

            int playerIndex = -1;

            for (int i = 0; i < 2; ++i)
            {
                if (players[i].connected &&
                    sameAddress(
                        players[i].address, sender))
                {
                    playerIndex = i;
                    break;
                }
            }

            // Register a new player.
            if (message == "JOIN")
            {
                if (playerIndex == -1)
                {
                    for (int i = 0; i < 2; ++i)
                    {
                        if (!players[i].connected)
                        {
                            playerIndex = i;

                            players[i].address = sender;
                            players[i].connected = true;

                            std::cout << "Player "
                                      << players[i].symbol
                                      << " joined\n";

                            break;
                        }
                    }
                }

                if (playerIndex == -1)
                {
                    sendPacket(server, sender, "BUSY");
                    continue;
                }

                std::string reply = "ROLE ";
                reply += players[playerIndex].symbol;

                sendPacket(server, sender, reply);

                broadcastState();
                continue;
            }

            // Reject unregistered players.
            if (playerIndex == -1)
            {
                sendPacket(
                    server,
                    sender,
                    bothConnected()
                        ? "BUSY"
                        : "ERROR: Join first");

                continue;
            }

            Player& player = players[playerIndex];

            // Return the current game state.
            if (message == "STATUS")
            {
                sendState(player);
                continue;
            }

            // Disconnect a player.
            if (message == "QUIT")
            {
                sendPacket(server, sender, "BYE");

                std::cout << "Player "
                          << player.symbol
                          << " disconnected\n";

                player.connected = false;

                game.reset();

                broadcast("OPPONENT_LEFT");
                broadcastState();

                continue;
            }

            // Start another game.
            if (message == "RESTART")
            {
                if (!bothConnected())
                {
                    sendPacket(
                        server, sender,
                        "ERROR: Waiting for opponent");

                    continue;
                }

                if (!game.isFinished())
                {
                    sendPacket(
                        server, sender,
                        "ERROR: Game is still running");

                    continue;
                }

                game.reset();
                ++gameNumber;

                std::cout << "Game #"
                          << gameNumber
                          << " started\n";

                broadcastState();
                continue;
            }

            // Process a move.
            if (message.starts_with("MOVE "))
            {
                if (!bothConnected())
                {
                    sendPacket(
                        server, sender,
                        "ERROR: Waiting for opponent");

                    continue;
                }

                if (message.size() != 6 ||
                    message[5] < '1' ||
                    message[5] > '9')
                {
                    sendPacket(
                        server, sender,
                        "ERROR: Invalid cell");

                    continue;
                }

                int cell = message[5] - '0';

                std::string result =
                    game.makeMove(player.symbol, cell);

                if (result != "OK")
                {
                    sendPacket(
                        server, sender, result);

                    sendState(player);
                    continue;
                }

                std::cout << "\nPlayer "
                          << player.symbol
                          << " moved to " << cell
                          << '\n';

                std::cout << game.toText()
                          << "\n\n";

                if (game.winner() != '.')
                {
                    std::cout << "Winner: "
                              << game.winner()
                              << '\n';
                }
                else if (game.isDraw())
                {
                    std::cout << "Draw!\n";
                }
                else
                {
                    std::cout << "Next turn: "
                              << game.currentTurn()
                              << '\n';
                }

                broadcastState();
                continue;
            }

            sendPacket(
                server, sender,
                "ERROR: Unknown command");
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Server error: "
                  << e.what() << '\n';

        return 1;
    }
}
