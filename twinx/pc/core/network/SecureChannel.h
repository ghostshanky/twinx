#pragma once
#include <vector>
#include <string>
#include <cstdint>

class SecureChannel {
public:
    SecureChannel(int socket);
    ~SecureChannel();

    bool authenticate(const std::string& password);
    void sendEncrypted(const std::vector<uint8_t>& data);
    std::vector<uint8_t> receiveEncrypted();

private:
    int socket_ = -1;
    std::vector<uint8_t> key_;
};
