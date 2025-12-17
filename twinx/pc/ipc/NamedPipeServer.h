#pragma once
#include <vector>
#include <cstdint>
#include <mutex>
#include <thread>
#include <atomic>
#include <windows.h>

class NamedPipeServer {
public:
    static NamedPipeServer& instance();
    void start();
    void stop();
    void broadcast(const std::vector<uint8_t>& data);

private:
    NamedPipeServer() {}
    ~NamedPipeServer();

    void listenLoop();
    void handleClient(HANDLE hPipe);

    std::atomic<bool> running_{false};
    std::thread listenThread_;
    
    std::mutex clientsMutex_;
    std::vector<HANDLE> clients_;
};
