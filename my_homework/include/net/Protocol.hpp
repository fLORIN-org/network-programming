
#pragma once

#include <string>
#include <stdexcept>

namespace net
{
    template<typename Socket>
    void sendLine(Socket& socket, const std::string& message)
    {
        socket.send(message + "\n");
    }

    template<typename Socket>
    bool receiveLine(Socket& socket, std::string& message)
    {
        message.clear();

        while (true)
        {
            std::string data = socket.receive(1);

            if (data.empty())
            {
                if (!message.empty())
                    throw std::runtime_error("Incomplete message");

                return false;
            }

            if (data[0] == '\n')
                return true;

            message += data[0];

            if (message.size() > 65536)
                throw std::runtime_error("Message too long");
        }
    }
}
