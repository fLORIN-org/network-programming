# Сетевое программирование

Практические и домашние задания по дисциплине «Сетевое программирование».

## Используемые технологии

- C++20
- CMake
- GCC / MinGW
- Winsock2
- Berkeley sockets
- TCP и UDP
- std::thread, std::mutex, std::atomic
- poll / WSAPoll
- Visual Studio Code
- Git и GitHub

## Выполненные задания

| № | Задание | Исходный код |
|---|---|---|
| 0 | Синхронный чат | [hw0_sync_chat](my_homework/hw0_sync_chat) |
| 1 | Применение ООП на примере сокетов | [hw1_oop](my_homework/hw1_oop) |
| 2 | Камень-ножницы-бумага | [hw2_rps](my_homework/hw2_rps) |
| 3 | Система заявок в техподдержку | [hw3_tickets](my_homework/hw3_tickets) |
| 4 | Многопользовательский чат | [hw4_chat](my_homework/hw4_chat) |
| 5 | UDP-игра «Крестики-нолики» | [hw5_udp_tic_tac_toe](my_homework/hw5_udp_tic_tac_toe) |
| 6 | TFTP: запись файлов (WRQ) | [hw6_tftp](my_homework/hw6_tftp) |

## Структура проекта

```text
network-programming/
├── client_server/
├── include/
└── my_homework/
    ├── CMakeLists.txt
    ├── hw0_sync_chat/
    ├── hw1_oop/
    ├── hw2_rps/
    ├── hw3_tickets/
    ├── hw4_chat/
    ├── hw5_udp_tic_tac_toe/
    ├── hw6_tftp/
    ├── include/net/
    └── src/
```

## Сборка на Windows

Необходимы CMake и компилятор GCC с поддержкой C++20.

```powershell
git clone https://github.com/fLORIN-org/network-programming.git
cd network-programming

cmake -S my_homework -B build-homework -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++
cmake --build build-homework -j 4
```

Исполняемые файлы находятся в `my_homework/bin`.

## Запуск приложений

Сначала необходимо запустить сервер, затем соответствующих клиентов в отдельных терминалах.

| Задание | Сервер | Клиент | Порт |
|---|---|---|---|
| 0 | hw0_server.exe | hw0_client.exe | 12345 |
| 1 | hw1_server.exe | hw1_client.exe | 12345 |
| 2 | hw2_server.exe | hw2_client.exe | 12346 |
| 3 | hw3_server.exe | hw3_client.exe | 12347 |
| 4 | hw4_server_threads.exe | hw4_client.exe | 12348 |
| 4 | hw4_server_poll.exe | hw4_client.exe | 12349 |
| 5 | hw5_server.exe | hw5_client.exe | 12350 |
| 6 | hw6_server.exe | TFTP / Python | 6969 |

Задания №0 и №1 используют одинаковый порт, поэтому их серверы следует запускать по отдельности.

## Сборка на Linux

```bash
cmake -S my_homework -B build-homework
cmake --build build-homework -j 4
```

В исходном коде предусмотрена поддержка Windows и Linux. Актуальная версия проекта собрана на Windows с использованием MinGW.

## Особенности реализации

- RAII и управление временем жизни сокетов.
- Приватное наследование и ограничение интерфейсов классов.
- Статическая библиотека netlib.
- Обработка границ TCP-сообщений.
- Сериализация и десериализация заявок.
- Сохранение заявок в tickets.txt.
- Многопоточная обработка подключений.
- Асинхронное получение сообщений.
- Обработка подключений через polling.
- Игровая логика и проверка ходов по UDP.

## Учебные материалы

Исходный репозиторий преподавателя:
https://github.com/worriedlemon/TOPCollege-SysNet

Оригинальные учебные примеры сохранены. Выполненные задания расположены в каталоге `my_homework`.