// TFTP - Trivial FTP, описан в RFC 1350
// TFTP - бинарный, формат пакета:
//
// +--------------+--------------------------------+
// | OC (2 б. BE) |          DATA (514 б.)         |
// +--------------+--------------------------------+
//
// TFTP построен поверх протокола UDP и для него выделен основной порт 69.
// Команды посылаются вместе с данными:
// 0x0001 = RRQ (Read Request) - запрос на чтение (получение файла с удаленного ресурса)
// 0x0002 = WRQ (Write Request) - запрос на запись (передача файла на удаленный ресурс)
// 0x0003 = DATA - отправляемые данные файла
// 0x0004 = ACK (Acknowledged) - подтверждение получения данных
// 0x0005 = TFTP_ERROR - пакет данных, хранящий ошибочное сообщение
//
// В зависимости от OC (operational code/opcode) формат данных в пакете меняется
// 1) Для RRQ/WRQ:
// +--------------+-----------------+----+-----------------+----+
// | OC (2 б. BE) | PATH (C-string) | \0 | MODE (C-string) | \0 | ... 
// +--------------+-----------------+----+-----------------+----+
// 2) Для TFTP_ERROR:
// +--------------+------------------+----+
// | OC (2 б. BE) | TFTP_ERROR (C-string) | \0 |
// +--------------+------------------+----+
// 3) Для DATA:
// +--------------+--------------+---------------------------+
// | OC (2 б. BE) | PN (2 б. BE) | BYTES (512 б. или меньше) |
// +--------------+--------------+---------------------------+
//
// Здесь:
// PN (Packet Number) - номер пакета (число от 1 до 65535)
// BYTES: если пакет имеет размер меньше 512 байт (0-511), то файл кончился
// Вопрос? Каков максимальный размер может быть для переданного файла?
// 2^9 байт * 2^16 байт = 2^25 байт = 32 Мбайт
//
// 4) Для ACK
// +--------------+--------------+
// | OC (2 б. BE) | PN (2 б. BE) |
// +--------------+--------------+
// 
//
// FTP - File Transfer (Transmission) Protocol (1971 г.), описан в RFC 959
// FTP - текстовый.
// FTP построен поверх протокола TCP.
// 1) Порт команд (порт TCP = 21, все в netascii)
//    - PWD/CWD    - показать и сменить директорию
//    - RETR/STOR  - получить и загрузить файл
//    - DELE       - удалить файл
//    - RNFR/RNTO  - переименовать файл
//    - ...
// 2) Порт данных (порт TCP = 20)

#include <iostream>
#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
using netsize_t = int;
#define Startup() do { WSADATA wsa{}; if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1; } while (0)
#define Cleanup() WSACleanup()
inline void close(socket_t sock) { closesocket(sock); }
#else
#include <network_common.hpp>
#endif
#include <polling.hpp>

#include <iostream>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <cstdint>
#include <string>
#include <algorithm>
#include <cctype>

namespace TftpCode
{

using Type = uint16_t;

enum : Type
{
    RRQ = 0x0001,
    WRQ = 0x0002,
    DATA = 0x0003,
    ACK = 0x0004,
    TFTP_ERROR = 0x0005,
};

} // namespace TftpCode

#pragma pack(push, 1)
struct TftpPacket
{
    TftpCode::Type opcode;
    union
    {
        struct
        {
            uint16_t pnum;
            char filedata[512];
        } block;
        char data[514];
    };
};
#pragma pack(pop)


namespace fs = std::filesystem;

bool sameClient(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

bool safeName(const std::string& name)
{
    return !name.empty() && name != "." && name != ".." &&
           name.find_first_of("/\\:") == std::string::npos;
}

void sendError(socket_t sock, const sockaddr_in& client, uint16_t code, const char* message)
{
    TftpPacket reply{};
    reply.opcode = htons(TftpCode::TFTP_ERROR);
    reply.block.pnum = htons(code);
    const auto len = std::strlen(message) + 1;
    std::memcpy(reply.block.filedata, message, len);
    sendto(sock, reinterpret_cast<const char*>(&reply), static_cast<netsize_t>(4 + len), 0,
           reinterpret_cast<const sockaddr*>(&client), sizeof(client));
}

bool sendAck(socket_t sock, const sockaddr_in& client, uint16_t number)
{
    TftpPacket ack{};
    ack.opcode = htons(TftpCode::ACK);
    ack.block.pnum = htons(number);
    return sendto(sock, reinterpret_cast<const char*>(&ack), 4, 0,
                  reinterpret_cast<const sockaddr*>(&client), sizeof(client)) == 4;
}

void receiveFile(socket_t sock, const sockaddr_in& client, const std::string& name)
{
    const fs::path directory(FILES_PATH);
    std::error_code ec;
    fs::create_directories(directory, ec);
    if (ec) { sendError(sock, client, 2, "Cannot create directory"); return; }

    const fs::path original = directory / name;
    fs::path path = original;
    // Transfers are sequential; keep existing files and use numbered suffixes.
    for (unsigned i = 1; fs::exists(fs::symlink_status(path)); ++i)
        path = directory / (original.stem().string() + "_" +
                            std::to_string(i) + original.extension().string());

    std::ofstream file(path, std::ios::binary);
    if (!file) { sendError(sock, client, 2, "Cannot open file"); return; }

    uint16_t last = 0;
    bool complete = false;
    int retries = 0;
    while (sendAck(sock, client, last))
    {
        pollfd_t pfd{};
        pfd.fd = sock;
        pfd.events = POLLIN;
        const int ready = poll(&pfd, 1, 1500);
        if (ready <= 0)
        {
            if (++retries >= 5 || ready < 0) break;
            continue;
        }
        char buffer[517]{};
        sockaddr_in sender{};
        socklen_t length = sizeof(sender);
        const auto count = recvfrom(sock, buffer, sizeof(buffer), 0,
                                    reinterpret_cast<sockaddr*>(&sender), &length);
        if (count < 4 || count > 516)
        {
            if (++retries >= 5) break;
            continue;
        }
        if (!sameClient(client, sender))
        {
            sendError(sock, sender, 5, "Unknown transfer ID");
            if (++retries >= 5) break;
            continue;
        }
        TftpPacket data{};
        std::memcpy(&data, buffer, static_cast<size_t>(count));
        if (ntohs(data.opcode) == TftpCode::TFTP_ERROR) break;
        if (ntohs(data.opcode) != TftpCode::DATA ||
            ntohs(data.block.pnum) != static_cast<uint16_t>(last + 1))
        {
            // Repeated blocks receive the last ACK without another write.
            if (++retries >= 5) break;
            continue;
        }
        const auto size = count - 4;
        file.write(data.block.filedata, size);
        if (size < 512) file.close();
        if (!file)
        {
            sendError(sock, client, 3, "Disk write failed");
            break;
        }
        last = ntohs(data.block.pnum);
        retries = 0;
        if (size < 512)
        {
            complete = true;
            sendAck(sock, client, last);
            std::cout << "Saved: " << path << std::endl;
            break;
        }
    }
    if (!complete)
    {
        file.close();
        fs::remove(path, ec);
        std::cerr << "Upload interrupted: " << path << std::endl;
    }
}

int main()
{
    Startup();

    // Создаем файловый дескриптор сокета:
    // - AF_INET означает "Address Family - internet IPv4"
    // - SOCK_STREAM - это потоковый сокет, для взаимодействия по сети будет использоваться
    //                 протокол транспортного уровня TCP (выполняется контроль передачи)
    // - 0 - протокол выбирается автоматически, однако можно указать что-либо конкретное
    socket_t sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror( errno ) << std::endl;
        return 1;
    }

    // Задаем адрес сервера, по которому будет закреплен сокет 
    // Например, 127.0.0.1:12345
    // По хорошему, этот адрес должен быть не петлей, но для теста сойдет
    std::string address = "127.0.0.1";
    short port = 6969;

    // Этими действиями мы преобразуем адрес к нужному внутреннему представлению
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    // Обратите внимание на функцию htons - она расшифровывается как
    // Host TO Network Short - перевести порядок следования байт в числе типа short из хостового в сетевой
    // Сетевой порядок следования байт - это Big Endian, а на хосте с архитектурой x86 - Little Endian.
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Закрепляем сокет сервера за переданным адресом
    int rv = bind(sock, reinterpret_cast< sockaddr* >( &addr ), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror( errno ) << std::endl;
        close(sock); // При любой ошибке и дальше нужно сначала закрыть сокет, а потом выйти
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    pollfd_t pfd{ .fd = sock, .events = POLLIN, .revents = 0 };

    TftpPacket packet{};
    while (poll(&pfd, 1, -1) > 0)
    {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(sockaddr_in);

        // Принимаем данные с клиента с помощью recv
        // В Unix для тех же целей можно использовать read()
        int bytes = recvfrom(sock, reinterpret_cast<char*>(&packet), static_cast<netsize_t>(sizeof(packet)), 0,
                                 reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (bytes < 0) break;
        if (bytes < 2) continue;

        // Читаем операционный код
        packet.opcode = ntohs(packet.opcode);
        using namespace TftpCode;
        std::string filename;
        if (packet.opcode == RRQ || packet.opcode == WRQ)
        {
            const char* end = packet.data + bytes - 2;
            const char* zero = std::find(static_cast<const char*>(packet.data), end, '\0');
            if (zero == end || zero + 1 == end)
            {
                sendError(sock, clientAddress, 4, "Invalid request");
                continue;
            }
            const char* modeEnd = std::find(zero + 1, end, '\0');
            filename.assign(packet.data, static_cast<size_t>(zero - packet.data));
            std::string mode(zero + 1, modeEnd);
            std::transform(mode.begin(), mode.end(), mode.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (modeEnd == end || mode != "octet" || !safeName(filename))
            {
                sendError(sock, clientAddress, 4, "Use octet and a simple filename");
                continue;
            }
        }
        switch (packet.opcode)
        {
        // Обрабатываем запрос на получение файла
        case RRQ:
            {
                // Достаем имя файла из пакета
                std::filesystem::path filePath = filename;
                if (filePath.is_absolute())
                {
                    std::cerr << "File path " << filePath << " is absolute, continue..." << std::endl;
                    continue;
                }

                filePath = std::filesystem::path( FILES_PATH ) / filePath;

                // Открываем файл в двоичном режиме
                std::ifstream file(filePath, std::ios::binary);
                if (!file.is_open())
                {
                    sendError(sock, clientAddress, 1, "File not found");
                    continue;
                }

                // Пока файл не кончился, отправляем пакеты DATA с последовательными номерами
                uint16_t pnum = 0;
                while (!file.eof())
                {
                    packet.opcode = htons(DATA);
                    packet.block.pnum = htons(++pnum);
                    file.read(packet.block.filedata, sizeof(packet.block.filedata));

                    size_t plen = sizeof(packet.opcode) + sizeof(packet.block.pnum) + file.gcount();
                    bytes = sendto(sock, reinterpret_cast<const char*>(&packet), static_cast<netsize_t>(plen), 0,
                                   reinterpret_cast<sockaddr*>(&clientAddress), sizeof(clientAddress));
                    if (bytes < static_cast<int>(plen))
                    {
                        if (bytes == -1)
                        {
                            std::cerr << "Error occurred: " << std::strerror(errno) << std::endl;
                        }
                        else
                        {
                            std::cerr << "Packet sent incompletely." << std::endl;
                        }
                        break;
                    }

                    // Обрабатываем ответ ACK на DATA (на самом деле, просто получаем, никак не обрабатывая, для простоты)
                    pfd.revents = 0;
                    if (poll(&pfd, 1, 5000) <= 0) break;
                    sockaddr_in sender{};
                    socklen_t senderLength = sizeof(sender);
                    bytes = recvfrom(sock, reinterpret_cast<char*>(&packet), static_cast<netsize_t>(sizeof(packet)), 0,
                                     reinterpret_cast<sockaddr*>(&sender), &senderLength);
                    if (bytes < 4 || !sameClient(clientAddress, sender)) break;
                    if (ntohs(packet.opcode) != ACK || ntohs(packet.block.pnum) != pnum)
                    {
                        std::cerr << "Invalid ACK" << std::endl;
                        break;
                    }
                }

                std::cout << "File " << filePath << " successfully transfered!" << std::endl;
            }
            break;
        // Обрабатываем запрос на отправку
        case WRQ:
            {
                receiveFile(sock, clientAddress, filename);
            }
            break;
        // Остальное не обрабатываем
        default:
            std::cerr << std::hex << "Incorrect opcode = 0x" << packet.opcode << std::endl;
            break;
        }
    }

    // Закрываем сокет, вместе с ним соединение
    close(sock);

    Cleanup();
    return 0;
}