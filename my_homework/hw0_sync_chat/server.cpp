
#include "network.hpp"

int main()
{
    if (!startup())
    {
        std::cerr << "Network startup failed\n";
        return 1;
    }

    socket_t server = socket(AF_INET, SOCK_STREAM, 0);

    if (server == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed\n";
        cleanup();
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(12345);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    if (bind(server, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) != 0 ||
        listen(server, 2) != 0)
    {
        std::cerr << "Bind or listen failed\n";
        close_socket(server);
        cleanup();
        return 1;
    }

    std::cout << "Server started on 127.0.0.1:12345\n";
    std::cout << "Waiting for client 1...\n";

    socket_t client1 = accept(server, nullptr, nullptr);

    if (client1 == INVALID_SOCKET)
    {
        close_socket(server);
        cleanup();
        return 1;
    }

    std::cout << "Client 1 connected\n";
    std::cout << "Waiting for client 2...\n";

    socket_t client2 = accept(server, nullptr, nullptr);

    if (client2 == INVALID_SOCKET)
    {
        close_socket(client1);
        close_socket(server);
        cleanup();
        return 1;
    }

    std::cout << "Client 2 connected\n";
    std::cout << "Chat started\n";

    if (send_message(client1, "1") &&
        send_message(client2, "2"))
    {
        std::string message;

        while (true)
        {
            if (!receive_message(client1, message))
                break;

            std::cout << "Client 1: " << message << '\n';

            if (!send_message(client2, message))
                break;

            if (message == ".exit")
                break;

            if (!receive_message(client2, message))
                break;

            std::cout << "Client 2: " << message << '\n';

            if (!send_message(client1, message))
                break;

            if (message == ".exit")
                break;
        }
    }

    std::cout << "Chat finished\n";

    close_socket(client1);
    close_socket(client2);
    close_socket(server);

    cleanup();
    return 0;
}
