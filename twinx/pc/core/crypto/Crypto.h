#pragma once
#include <vector>
#include <string>

class Crypto {
public:
    static std::vector<uint8_t> deriveKey(
        const std::string& password,
        const std::vector<uint8_t>& salt
    );

    // encrypt: returns concatenated [IV(12) | ciphertext | tag(16)]
    static std::vector<uint8_t> encrypt(
        const std::vector<uint8_t>& key,
        const std::vector<uint8_t>& plaintext
    );

    // decrypt expects input formatted as [IV(12) | ciphertext | tag(16)]
    static std::vector<uint8_t> decrypt(
        const std::vector<uint8_t>& key,
        const std::vector<uint8_t>& ciphertextWithIvAndTag
    );
};
