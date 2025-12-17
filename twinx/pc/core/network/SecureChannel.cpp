#include "SecureChannel.h"
#include "../../crypto/Crypto.h"
#include <winsock2.h>
#include <vector>
#include <string>
#include <random>
#include <stdexcept>
#include "../util/Log.h"

static bool sendAll(int sock, const char* buf, int len) {
    int total = 0;
    while (total < len) {
        int sent = send(sock, buf + total, len - total, 0);
        if (sent == SOCKET_ERROR || sent == 0) return false;
        total += sent;
    }
    return true;
}

static bool recvAll(int sock, char* buf, int len) {
    int total = 0;
    while (total < len) {
        int r = recv(sock, buf + total, len - total, 0);
        if (r == SOCKET_ERROR || r == 0) return false;
        total += r;
    }
    return true;
}

SecureChannel::SecureChannel(int socket) : socket_(socket) {}

SecureChannel::~SecureChannel() {
    if (socket_ != -1) {
        closesocket(socket_);
        socket_ = -1;
    }
}

bool SecureChannel::authenticate(const std::string& password) {
    // Generate salt
    std::vector<uint8_t> salt(16);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);
    for (auto& byte : salt) {
        byte = dis(gen);
    }

    // Send salt (length-prefixed)
    uint32_t saltLen = (uint32_t)salt.size();
    uint32_t saltLenLE = htonl(saltLen);
    if (!sendAll(socket_, (char*)&saltLenLE, sizeof(saltLenLE))) {
        LOG_ERROR("Failed to send salt length during auth");
        return false;
    }
    if (!sendAll(socket_, (char*)salt.data(), salt.size())) {
        LOG_ERROR("Failed to send salt during auth");
        return false;
    }

    // Derive key
    key_ = Crypto::deriveKey(password, salt);

    // Receive challenge (length-prefixed)
    uint32_t challengeLenLE;
    if (!recvAll(socket_, (char*)&challengeLenLE, sizeof(challengeLenLE))) {
        LOG_ERROR("Failed to receive challenge length during auth");
        return false;
    }
    uint32_t challengeLen = ntohl(challengeLenLE);
    if (challengeLen == 0 || challengeLen > 65536) return false;
    std::vector<uint8_t> challenge(challengeLen);
    if (!recvAll(socket_, (char*)challenge.data(), challengeLen)) {
        LOG_ERROR("Failed to receive challenge during auth");
        return false;
    }

    // Encrypt challenge and send back (Crypto::encrypt prepends IV)
    auto response = Crypto::encrypt(key_, challenge);
    uint32_t respLen = (uint32_t)response.size();
    uint32_t respLenLE = htonl(respLen);
    if (!sendAll(socket_, (char*)&respLenLE, sizeof(respLenLE))) {
        LOG_ERROR("Failed to send response length during auth");
        return false;
    }
    if (!sendAll(socket_, (char*)response.data(), respLen)) {
        LOG_ERROR("Failed to send response during auth");
        return false;
    }

    // Receive auth result (1 byte)
    uint8_t result = 0;
    if (!recvAll(socket_, (char*)&result, 1)) {
        LOG_ERROR("Failed to receive auth result");
        return false;
    }
    if (result == 1) {
        LOG_INFO("SecureChannel authentication successful");
        return true;
    } else {
        LOG_WARN("SecureChannel authentication failed");
        return false;
    }
}

void SecureChannel::sendEncrypted(const std::vector<uint8_t>& data) {
    auto encrypted = Crypto::encrypt(key_, data);
    uint32_t length = (uint32_t)encrypted.size();
    uint32_t lengthLE = htonl(length);
    if (!sendAll(socket_, (char*)&lengthLE, sizeof(lengthLE))) {
        LOG_ERROR("sendEncrypted: failed to send length");
        throw std::runtime_error("send failed");
    }
    if (!sendAll(socket_, (char*)encrypted.data(), encrypted.size())) {
        LOG_ERROR("sendEncrypted: failed to send payload");
        throw std::runtime_error("send failed");
    }
}

std::vector<uint8_t> SecureChannel::receiveEncrypted() {
    uint32_t lengthLE;
    if (!recvAll(socket_, (char*)&lengthLE, sizeof(lengthLE))) {
        LOG_WARN("receiveEncrypted: failed to read length");
        return {};
    }
    uint32_t length = ntohl(lengthLE);
    if (length == 0 || length > 10 * 1024 * 1024) return {};
    std::vector<uint8_t> encrypted(length);
    if (!recvAll(socket_, (char*)encrypted.data(), length)) {
        LOG_WARN("receiveEncrypted: failed to read payload");
        return {};
    }
    return Crypto::decrypt(key_, encrypted);
}
