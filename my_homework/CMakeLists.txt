cmake_minimum_required(VERSION 3.10)
project(SysNetHomework CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

find_package(Threads REQUIRED)

# ДЗ №1: библиотека с классами TcpSocket / TcpClient / TcpServer
add_library(netlib STATIC src/TcpSocket.cpp)
target_include_directories(netlib PUBLIC include)
if(WIN32)
    target_link_libraries(netlib PUBLIC ws2_32)
endif()

# ДЗ №1: эхо-клиент и эхо-сервер
add_executable(hw1_server hw1_oop/server.cpp)
add_executable(hw1_client hw1_oop/client.cpp)
target_link_libraries(hw1_server netlib)
target_link_libraries(hw1_client netlib)

# ДЗ №2: камень-ножницы-бумага
add_executable(hw2_server hw2_rps/server.cpp)
add_executable(hw2_client hw2_rps/client.cpp)
target_link_libraries(hw2_server netlib)
target_link_libraries(hw2_client netlib)

# ДЗ №3: заявки в техподдержку
add_executable(hw3_server hw3_tickets/server.cpp)
add_executable(hw3_client hw3_tickets/client.cpp)
target_include_directories(hw3_server PRIVATE hw3_tickets)
target_include_directories(hw3_client PRIVATE hw3_tickets)
target_link_libraries(hw3_server netlib)
target_link_libraries(hw3_client netlib)

# ДЗ №4: чат (потоки / poll)
add_executable(hw4_server_threads hw4_chat/server_threads.cpp)
add_executable(hw4_server_poll hw4_chat/server_poll.cpp)
add_executable(hw4_client hw4_chat/client.cpp)
foreach(target hw4_server_threads hw4_server_poll hw4_client)
    target_link_libraries(${target} Threads::Threads)
    if(WIN32)
        target_link_libraries(${target} ws2_32)
    endif()
endforeach()


# HW0: synchronous TCP chat
add_executable(hw0_server hw0_sync_chat/server.cpp)
add_executable(hw0_client hw0_sync_chat/client.cpp)

if(WIN32)
    target_link_libraries(hw0_server PRIVATE ws2_32)
    target_link_libraries(hw0_client PRIVATE ws2_32)
endif()

# HW5: UDP Tic-Tac-Toe
add_executable(hw5_server hw5_udp_tic_tac_toe/server.cpp)
add_executable(hw5_client hw5_udp_tic_tac_toe/client.cpp)

target_link_libraries(hw5_client PRIVATE Threads::Threads)

if(WIN32)
    target_link_libraries(hw5_server PRIVATE ws2_32)
    target_link_libraries(hw5_client PRIVATE ws2_32)
endif()

# HW6: TFTP server (RRQ / WRQ)
add_subdirectory(hw6_tftp)
