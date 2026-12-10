#pragma once

// Общие определения для работы с сокетами Беркли на Windows и Linux.
// Здесь спрятаны все платформо-зависимые детали, чтобы код клиента и
// сервера выглядел одинаково на обеих системах.

#ifndef NETWORK_COMMON_H
#define NETWORK_COMMON_H

#if defined(_WIN32) || defined(WIN32)

// ---------- Windows ----------
#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <iostream>

// Автоматическая линковка работает только в MSVC, в MinGW ws2_32 подключаем
// флагом -lws2_32 (это уже сделано в build.cmd и в CMakeLists.txt)
#if defined(_MSC_VER)
#pragma comment(lib, "ws2_32.lib")
#endif

// В Windows этих типов нет, вводим свои, чтобы код совпадал с Unix-версией
#if !defined(_SSIZE_T_DEFINED)
using ssize_t = int;
#define _SSIZE_T_DEFINED
#endif

using socket_t = SOCKET; // дескриптор сокета в Windows
using netsize_t = int;   // send/recv в Windows принимают int

// Кроссплатформенная обёртка над closesocket
inline void close(socket_t socket)
{
    closesocket(socket);
}

// Загрузка WinAPI (нужна только на Windows)
// Заодно переводим консоль в UTF-8, иначе русский текст в cmd выглядит «кракозябрами»
#define Startup() \
    WSADATA wsaData{}; \
    do { \
        SetConsoleOutputCP(CP_UTF8); \
        SetConsoleCP(CP_UTF8); \
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) \
        { \
            std::cout << "WSAStartup failed" << std::endl; \
            return 1; \
        } \
    } while (0)

// Выгрузка WinAPI
#define Cleanup() WSACleanup()

#else

// ---------- Linux / Unix ----------
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#define INVALID_SOCKET -1

using socket_t = int;     // в Unix сокет — это файловый дескриптор
using netsize_t = size_t; // send/recv в Unix принимают size_t

// В Unix подгружать/выгружать ничего не нужно
inline void Startup() {}
inline void Cleanup() {}

#endif // _WIN32

#endif // NETWORK_COMMON_H
