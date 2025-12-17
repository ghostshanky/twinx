#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <iostream>
#include <atomic>
#include "UdpDiscovery.h"

static std::atomic<bool> g_discoveryRunning(false);
static std::thread g_discoveryThread;

void startDiscovery() {
    if (g_discoveryRunning.exchange(true)) return;

    g_discoveryThread = std::thread([]() {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed for discovery" << std::endl;
            g_discoveryRunning = false;
            return;
        }

        SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sock == INVALID_SOCKET) {
            std::cerr << "Discovery socket creation failed" << std::endl;
            WSACleanup();
            g_discoveryRunning = false;
            return;
        }

        int broadcast = 1;
        setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (char*)&broadcast, sizeof(broadcast));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(45678);
        addr.sin_addr.s_addr = INADDR_BROADCAST;

        const char* msg = R"({"type":"DISCOVER","deviceName":"Twinx-PC","platform":"WINDOWS"})";
        while (g_discoveryRunning) {
            sendto(sock, msg, (int)strlen(msg), 0, (sockaddr*)&addr, sizeof(addr));
            Sleep(2000);
        }

        closesocket(sock);
        WSACleanup();
        g_discoveryRunning = false;
    });
}

void stopDiscovery() {
    if (!g_discoveryRunning) return;
    g_discoveryRunning = false;
    if (g_discoveryThread.joinable()) g_discoveryThread.join();
}
