#include "TcpServer.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <iostream>
#include <atomic>
#include <vector>
#include <mutex>
#include "../util/Log.h"

static std::atomic<bool> g_serverRunning(false);
static std::thread g_serverThread;
static std::vector<std::thread> g_clientThreads;
static std::mutex g_clientThreadsMutex;

void startTcpServer(std::function<void(int)> onClient) {
    if (g_serverRunning.exchange(true)) return; // already running

    g_serverThread = std::thread([onClient]() {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            LOG_ERROR("WSAStartup failed");
            g_serverRunning = false;
            return;
        }

        SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (server == INVALID_SOCKET) {
            LOG_ERROR("Socket creation failed");
            WSACleanup();
            g_serverRunning = false;
            return;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(45679);
        addr.sin_addr.s_addr = INADDR_ANY;

        int opt = 1;
        setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

        if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            LOG_ERROR("Bind failed");
            closesocket(server);
            WSACleanup();
            g_serverRunning = false;
            return;
        }

        if (listen(server, 5) == SOCKET_ERROR) {
            LOG_ERROR("Listen failed");
            closesocket(server);
            WSACleanup();
            g_serverRunning = false;
            return;
        }

        LOG_INFO("TCP server listening on port 45679");
        while (g_serverRunning) {
            SOCKET client = accept(server, nullptr, nullptr);
            if (client == INVALID_SOCKET) {
                if (!g_serverRunning) break;
                LOG_WARN("Accept failed");
                continue;
            }

            LOG_INFO("Client accepted: socket=" << (int)client);
            try {
                // Start a client handler thread owned by the server
                std::thread t([onClient, client]() {
                    onClient((int)client);
                    closesocket((SOCKET)client);
                });
                std::lock_guard<std::mutex> lk(g_clientThreadsMutex);
                g_clientThreads.emplace_back(std::move(t));
            } catch (...) {
                LOG_WARN("Exception creating client thread");
                closesocket(client);
            }
        }

        LOG_INFO("TCP server stopping, joining client threads");
        // join client threads
        {
            std::lock_guard<std::mutex> lk(g_clientThreadsMutex);
            for (auto &t : g_clientThreads) {
                if (t.joinable()) t.join();
            }
            g_clientThreads.clear();
        }

        closesocket(server);
        WSACleanup();
        g_serverRunning = false;
    });
}

void stopTcpServer() {
    if (!g_serverRunning) return;
    g_serverRunning = false;
    // Trigger a dummy connection to unblock accept
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s != INVALID_SOCKET) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(45679);
        addr.sin_addr.s_addr = inet_addr("127.0.0.1");
        connect(s, (sockaddr*)&addr, sizeof(addr));
        closesocket(s);
    }
    if (g_serverThread.joinable()) g_serverThread.join();
}
