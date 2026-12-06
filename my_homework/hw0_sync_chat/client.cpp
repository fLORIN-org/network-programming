
#include "network.hpp"

int main()
{
    if (!startup())
    {
        std::cerr << "Network startup failed\n";
        return 1;
    }

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed\n";
        cleanup();
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(12345);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) != 0)
    {
        std::cerr << "Connection failed\n";
        close_socket(sock);
        cleanup();
        return 1;
    }

    std::cout << "Connected to server\n";
    std::cout << "Waiting for another client...\n";

    std::string role;

    if (!receive_message(sock, role) ||
        (role != "1" && role != "2"))
    {
        close_socket(sock);
        cleanup();
        return 1;
    }

    std::cout << "You are client " << role << '\n';
    std::cout << "Type .exit to finish chat\n";

    bool my_turn = (role == "1");
    std::string message;

    while (true)
    {
        if (my_turn)
        {
            std::cout << "You: ";

            if (!std::getline(std::cin, message))
                message = ".exit";

            if (!send_message(sock, message))
                break;

            if (message == ".exit")
                break;
        }
        else
        {
            std::cout << "Waiting for message...\n";

            if (!receive_message(sock, message))
                break;

            if (message == ".exit")
                break;

            std::cout << "Partner: " << message << '\n';
        }

        my_turn = !my_turn;
    }

    std::cout << "Chat finished\n";

    close_socket(sock);
    cleanup();

    return 0;
}
