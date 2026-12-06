
#include <iostream>
#include <exception>
#include "net/TcpServer.hpp"
#include "net/Console.hpp"
#include "net/Protocol.hpp"

int main()
{
    net::setupConsole();

    try
    {
        net::TcpServer server;
        server.start("127.0.0.1", 12345);

        std::cout << "Server started on 127.0.0.1:12345\n";
        std::cout << "Waiting for client...\n";

        net::TcpSocket client = server.accept();

        std::cout << "Client connected\n";

        std::string message;

        while (net::receiveLine(client, message))
        {
            if (message == ".exit")
                break;

            std::cout << "Received: " << message << '\n';

            net::sendLine(client, "Echo: " + message);
        }

        std::cout << "Client disconnected\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
