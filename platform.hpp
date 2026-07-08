#pragma once
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef SOCKET_INITIALIZER_HPP
#define SOCKET_INITIALIZER_HPP

#include <iostream>
#include <winsock2.h>

// Link with the ws2_32.lib library (required for Winsock functions on Windows)
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif

class SocketInitializer {
public:
    SocketInitializer() {
        WSADATA wsaData;
        // Request Winsock version 2.2
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0) {
            std::cerr << "WSAStartup failed with error code: " << result << std::endl;
            // Throw an runtime error to prevent the program from running without Winsock
            throw std::runtime_error("WSAStartup failed");
        }
        std::cout << "[Winsock] Initialized successfully. Version: "
                  << (int)LOBYTE(wsaData.wVersion) << "." << (int)HIBYTE(wsaData.wVersion)
                  << std::endl;
    }

    ~SocketInitializer() {
        // WSACleanup releases Winsock DLL resources
        int result = WSACleanup();
        if (result != 0) {
            std::cerr << "WSACleanup failed with error code: " << WSAGetLastError() << std::endl;
        } else {
            std::cout << "[Winsock] Cleaned up successfully." << std::endl;
        }
    }

    // Delete copy constructor and assignment operator to avoid multiple cleanups
    SocketInitializer(const SocketInitializer &) = delete;
    SocketInitializer &operator=(const SocketInitializer &) = delete;
};

#endif // SOCKET_INITIALIZER_HPP

#include <windows.h>
#else
#include <csignal>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SOCKET = int;
constexpr SOCKET INVALID_SOCKET = -1;
inline void closesocket(SOCKET s) { close(s); }
struct SocketInitializer {
    SocketInitializer() { std::signal(SIGPIPE, SIG_IGN); }
};
#endif
inline void setTimeouts(SOCKET client) {
#ifdef _WIN32
    DWORD timeout = 5000;
#else
    timeval timeout{5, 0};
#endif
    for (int option : {SO_RCVTIMEO, SO_SNDTIMEO})
        setsockopt(client, SOL_SOCKET, option, reinterpret_cast<const char *>(&timeout),
                   sizeof timeout);
}
