#include "NamedPipeServer.h"
#include "../core/util/Log.h"
#include <algorithm>
#include <string>

static const std::string PIPE_NAME = "\\\\.\\pipe\\TwinxIPC";

NamedPipeServer& NamedPipeServer::instance() {
    static NamedPipeServer instance;
    return instance;
}

NamedPipeServer::~NamedPipeServer() {
    stop();
}

void NamedPipeServer::start() {
    if (running_.exchange(true)) return;
    listenThread_ = std::thread(&NamedPipeServer::listenLoop, this);
}

void NamedPipeServer::stop() {
    if (!running_) return;
    running_ = false;
    
    // Connect a dummy client to unblock ConnectNamedPipe? 
    // Or just let it die naturally or use CancelSynchronousIo if we tracked the thread.
    // For simplicity, we just join.
    if (listenThread_.joinable()) listenThread_.join();

    std::lock_guard<std::mutex> lock(clientsMutex_);
    for (HANDLE h : clients_) {
        CloseHandle(h);
    }
    clients_.clear();
}

void NamedPipeServer::listenLoop() {
    while (running_) {
        HANDLE hPipe = CreateNamedPipeA(
            PIPE_NAME.c_str(),
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            1024 * 1024, 1024 * 1024, // 1MB buffers
            0,
            NULL);

        if (hPipe == INVALID_HANDLE_VALUE) {
            LOG_ERROR("CreateNamedPipe failed");
            Sleep(1000);
            continue;
        }

        BOOL connected = ConnectNamedPipe(hPipe, NULL) ? TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        if (connected) {
            LOG_INFO("Pipe client connected");
            std::lock_guard<std::mutex> lock(clientsMutex_);
            clients_.push_back(hPipe);
            
            // Spawn a thread to read from client (monitor for disconnect)
            std::thread([this, hPipe]() {
                handleClient(hPipe);
            }).detach(); 
        } else {
            CloseHandle(hPipe);
        }
    }
}

void NamedPipeServer::handleClient(HANDLE hPipe) {
    char buffer[1024];
    DWORD bytesRead;
    while (running_) {
        // We just read to detect disconnect. We don't really process incoming UI commands in this iteration yet.
        // Or we could parse "ping" etc.
        BOOL ok = ReadFile(hPipe, buffer, sizeof(buffer), &bytesRead, NULL);
        if (!ok || bytesRead == 0) break; 
    }
    
    // Disconnected
    LOG_INFO("Pipe client disconnected");
    std::lock_guard<std::mutex> lock(clientsMutex_);
    auto it = std::find(clients_.begin(), clients_.end(), hPipe);
    if (it != clients_.end()) {
        clients_.erase(it);
    }
    CloseHandle(hPipe);
}

void NamedPipeServer::broadcast(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(clientsMutex_);
    for (HANDLE hPipe : clients_) {
        DWORD written;
        WriteFile(hPipe, data.data(), (DWORD)data.size(), &written, NULL);
    }
}

// Wrapper C-style functions for legacy compatibility if needed, 
// but we should update ServiceMain to use singleton.
void startNamedPipeServer() { NamedPipeServer::instance().start(); }
void stopNamedPipeServer() { NamedPipeServer::instance().stop(); }
