
#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <atomic>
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

std::string drawBoard(const std::string& board)
{
    if (board.size() != 9)
        return "Invalid board";

    std::string result;

    for (int i = 0; i < 9; ++i)
    {
        char cell = board[i];

        if (cell == '.')
            cell = static_cast<char>('1' + i);

        result += ' ';
        result += cell;
        result += ' ';

        if (i % 3 != 2)
            result += '|';
        else if (i != 8)
            result += "\n---+---+---\n";
    }

    return result;
}

void receiveLoop(
    socket_t sock,
    const sockaddr_in& server)
{
    char role = '?';

    while (running)
    {
        sockaddr_in sender{};
        std::string message;

        if (!receivePacket(sock, sender, message))
            continue;

        if (!sameAddress(sender, server))
            continue;

        if (message.starts_with("ROLE ") &&
            message.size() == 6)
        {
            role = message[5];

            print("You are player " +
                  std::string(1, role));

            continue;
        }

        if (message == "BUSY")
        {
            print("Server is full. Press Enter to exit.");

            running = false;
            break;
        }

        if (message == "BYE")
        {
            running = false;
            break;
        }

        if (message == "OPPONENT_LEFT")
        {
            print("Opponent disconnected");
            continue;
        }

        if (message.starts_with("STATE "))
        {
            std::istringstream input(message);

            std::string command;
            std::string board;
            std::string state;

            input >> command >> board >> state;

            std::string output =
                "\n" + drawBoard(board) + "\n\n";

            if (state == "WAIT")
            {
                output += "Waiting for opponent...";
            }
            else if (state == "TURN")
            {
                char turn = '?';
                input >> turn;

                if (turn == role)
                    output += "Your turn! Enter cell 1-9";
                else
                    output += "Opponent's turn";
            }
            else if (state == "WIN")
            {
                char winner = '?';
                input >> winner;

                if (winner == role)
                    output += "YOU WIN!";
                else
                    output += "YOU LOSE!";

                output += "\nType .restart for a new game";
            }
            else if (state == "DRAW")
            {
                output += "DRAW!";
                output += "\nType .restart for a new game";
            }

            print(output);
            continue;
        }

        print(message);
    }
}

int main()
{
    try
    {
        NetInit network;

        socket_t sock =
            socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

        if (sock == INVALID_SOCKET)
        {
            std::cerr << "Socket creation failed\n";
            return 1;
        }

        // Receive timeout allows the receiver
        // thread to finish without blocking forever.

#ifdef _WIN32
        DWORD timeout = 500;

        int timeoutResult = setsockopt(
            sock, SOL_SOCKET, SO_RCVTIMEO,
            reinterpret_cast<const char*>(&timeout),
            sizeof(timeout));
#else
        timeval timeout{};
        timeout.tv_usec = 500000;

        int timeoutResult = setsockopt(
            sock, SOL_SOCKET, SO_RCVTIMEO,
            &timeout, sizeof(timeout));
#endif

        if (timeoutResult != 0)
        {
            closeSocket(sock);
            std::cerr << "Cannot set receive timeout\n";
            return 1;
        }

        sockaddr_in server{};

        server.sin_family = AF_INET;
        server.sin_port = htons(SERVER_PORT);

        inet_pton(
            AF_INET,
            "127.0.0.1",
            &server.sin_addr);

        print("UDP Tic-Tac-Toe");
        print("Server: 127.0.0.1:12350");

        print("\nCommands:");
        print("1-9      - make a move");
        print(".status  - update board");
        print(".join    - repeat join request");
        print(".restart - new game");
        print(".exit    - leave game");

        if (!sendPacket(sock, server, "JOIN"))
        {
            closeSocket(sock);
            std::cerr << "Cannot send JOIN\n";
            return 1;
        }

        std::thread receiver;

        try
        {
            receiver = std::thread(
                receiveLoop, sock, server);
        }
        catch (...)
        {
            closeSocket(sock);
            throw;
        }

        std::string input;

        while (running)
        {
            if (!std::getline(std::cin, input))
                input = ".exit";

            if (!running)
                break;

            std::string command;

            if (input == ".exit")
            {
                sendPacket(sock, server, "QUIT");
                break;
            }
            else if (input == ".restart")
            {
                command = "RESTART";
            }
            else if (input == ".status")
            {
                command = "STATUS";
            }
            else if (input == ".join")
            {
                command = "JOIN";
            }
            else if (input.size() == 1 &&
                     input[0] >= '1' &&
                     input[0] <= '9')
            {
                command = "MOVE " + input;
            }
            else
            {
                print("Invalid command. Enter 1-9");
                continue;
            }

            if (!sendPacket(sock, server, command))
            {
                print("Failed to send command");
            }
        }

        running = false;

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
