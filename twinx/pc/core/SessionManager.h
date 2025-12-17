#pragma once
#include <string>
#include <thread>
#include <atomic>
#include "network/SecureChannel.h"

class SessionManager {
public:
    SessionManager();
    ~SessionManager();

    // Construct a manager for an already-accepted client socket. The session will
    // use `password` to authenticate the channel and `deviceId` is informational.
    SessionManager(int clientSocket, const std::string& password, const std::string& deviceId = "");

    // Start and stop the per-client session loop.
    bool start();
    void stop();
    bool isActive() const;

private:
    void sessionLoop();
    void handleMessage(const std::vector<uint8_t>& message);

    int clientSocket_ = -1;
    std::string password_;
    std::unique_ptr<SecureChannel> channel_;
    std::thread sessionThread_;
    std::atomic<bool> running_ {false};
    std::string deviceId_;
    // Streaming
    std::thread streamingThread_;
    std::atomic<bool> streamingRunning_{false};
    int streamWidth_ = 1280;
    int streamHeight_ = 720;
    int streamFps_ = 15;
    int streamBitrate_ = 2000000; // 2 Mbps
};
