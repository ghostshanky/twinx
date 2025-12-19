#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include "SessionManager.h"
#include "network/SecureChannel.h"
#include "../screen/DxgiCapture.h"
#include "../ipc/NamedPipeServer.h"
#include "../input/InputInjector.h"
#include "../system/CommandExec.h"
#include "../../protocol/message_types.h"
#include <iostream>
#include <vector>
#include <cstring>
#include "../core/util/Log.h"
#include "../stream/FrameCapturer.h"
#include "../stream/Encoder.h"
#include "../stream/StreamSender.h"
#include <chrono>
#include <thread>

SessionManager::SessionManager() : running_(false) {}

SessionManager::SessionManager(int clientSocket, const std::string& password, const std::string& deviceId)
    : clientSocket_(clientSocket), password_(password), deviceId_(deviceId) {}

SessionManager::~SessionManager() {
    stop();
}

bool SessionManager::start() {
    if (running_) return false;
    running_ = true;
    sessionThread_ = std::thread(&SessionManager::sessionLoop, this);
    return true;
}

void SessionManager::stop() {
    running_ = false;
    if (sessionThread_.joinable()) sessionThread_.join();
    if (channel_) channel_.reset();
    if (clientSocket_ != -1) {
        closesocket(clientSocket_);
        clientSocket_ = -1;
    }
}

bool SessionManager::isActive() const {
    return running_;
}

void SessionManager::sessionLoop() {
    // Attempt to establish secure channel and authenticate
    LOG_INFO("Session starting: authenticating client socket=" << clientSocket_);
    channel_.reset(new SecureChannel(clientSocket_));
    if (!channel_->authenticate(password_)) {
        // Authentication failed; close session
        LOG_WARN("Session authentication failed for socket=" << clientSocket_);
        running_ = false;
        return;
    }
    LOG_INFO("Session authentication succeeded for socket=" << clientSocket_);

    // Start streaming thread
    streamingRunning_ = true;
    streamingThread_ = std::thread([this]() {
        LOG_INFO("Streaming thread started for socket=" << clientSocket_);
        // Initialize capture and encoder inside this thread (COM-init in Encoder ctor)
        FrameCapturer capturer;
        if (!capturer.init(streamWidth_, streamHeight_)) {
            streamingRunning_ = false;
            return;
        }

        Encoder encoder;
        if (!encoder.init(streamWidth_, streamHeight_, streamBitrate_, streamFps_)) {
            streamingRunning_ = false;
            return;
        }

        const int frameIntervalMs = (streamFps_ > 0) ? (1000 / streamFps_) : 66;

        while (streamingRunning_ && running_) {
            auto rgba = capturer.captureRGBA();
            if (rgba.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            try {
                auto h264 = encoder.encode(rgba);
                if (!h264.empty()) {
                    StreamSender::sendFrame(*channel_, h264);
                }
            } catch (...) {
                // on send/encode error, stop streaming
                streamingRunning_ = false;
                break;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(frameIntervalMs));
        }

        encoder.shutdown();
        LOG_INFO("Streaming thread exiting for socket=" << clientSocket_);
    });

    while (running_) {
        try {
            auto msg = channel_->receiveEncrypted();
            if (msg.empty()) {
                // Channel closed or auth failed
                break;
            }
            handleMessage(msg);
        } catch (...) {
            break;
        }
    }

    // Stop streaming if running
    streamingRunning_ = false;
    if (streamingThread_.joinable()) streamingThread_.join();
}

void SessionManager::handleMessage(const std::vector<uint8_t>& message) {
    // Parse message header
    if (message.size() < sizeof(MessageHeader)) return;

    const MessageHeader* header = reinterpret_cast<const MessageHeader*>(message.data());
    std::vector<uint8_t> payload(message.begin() + sizeof(MessageHeader), message.end());

    switch (header->type) {
        case COMMAND: {
            if (!payload.empty()) {
                char cmd = payload[0];
                switch (cmd) {
                    case 'M': // Mouse move
                        if (payload.size() >= 9) {
                            int x = 0; int y = 0;
                            memcpy(&x, &payload[1], sizeof(int));
                            memcpy(&y, &payload[5], sizeof(int));
                            InputInjector::mouseMove(x, y);
                        }
                        break;
                    case 'C': // Mouse click
                        InputInjector::mouseClick();
                        break;
                    case 'K': // Key press
                        if (payload.size() >= 3) {
                            WORD key = 0;
                            memcpy(&key, &payload[1], sizeof(WORD));
                            InputInjector::keyPress(key);
                        }
                        break;
                }
            }
            break;
        }
        case STREAM_FRAME: {
            NamedPipeServer::instance().broadcast(message);
            break;
        }
        default:
            break;
    }
}
