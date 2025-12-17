#include "Crypto.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/aes.h>
#include <vector>
#include <iostream>

std::vector<uint8_t> Crypto::deriveKey(
    const std::string& password,
    const std::vector<uint8_t>& salt
) {
    std::vector<uint8_t> key(32);
    PKCS5_PBKDF2_HMAC(
        password.c_str(),
        password.length(),
        salt.data(),
        salt.size(),
        100000,
        EVP_sha256(),
        32,
        key.data()
    );
    return key;
}

std::vector<uint8_t> Crypto::encrypt(
    const std::vector<uint8_t>& key,
    const std::vector<uint8_t>& plaintext
) {
    // AES-256-GCM encryption with random 12-byte IV. Output: IV || ciphertext || tag
    const size_t ivLen = 12;
    const size_t tagLen = 16;

    std::vector<uint8_t> iv(ivLen);
    if (!RAND_bytes(iv.data(), (int)ivLen)) {
        return {};
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    std::vector<uint8_t> ciphertext(plaintext.size());
    int outlen = 0;

    if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr)) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    if (1 != EVP_EncryptInit_ex(ctx, nullptr, nullptr, key.data(), iv.data())) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    if (!plaintext.empty()) {
        if (1 != EVP_EncryptUpdate(ctx, ciphertext.data(), &outlen, plaintext.data(), (int)plaintext.size())) {
            EVP_CIPHER_CTX_free(ctx);
            return {};
        }
    }

    int finallen = 0;
    EVP_EncryptFinal_ex(ctx, ciphertext.data() + outlen, &finallen);
    outlen += finallen;

    std::vector<uint8_t> tag(tagLen);
    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, (int)tagLen, tag.data());

    EVP_CIPHER_CTX_free(ctx);

    std::vector<uint8_t> out;
    out.reserve(ivLen + outlen + tagLen);
    out.insert(out.end(), iv.begin(), iv.end());
    out.insert(out.end(), ciphertext.begin(), ciphertext.begin() + outlen);
    out.insert(out.end(), tag.begin(), tag.end());
    return out;
}

std::vector<uint8_t> Crypto::decrypt(
    const std::vector<uint8_t>& key,
    const std::vector<uint8_t>& ciphertextWithIvAndTag
 ) {
    // AES-256-GCM decryption, expects: IV(12) || ciphertext || tag(16)
    const size_t ivLen = 12;
    const size_t tagLen = 16;
    if (ciphertextWithIvAndTag.size() <= ivLen + tagLen) return {};

    std::vector<uint8_t> iv(ciphertextWithIvAndTag.begin(), ciphertextWithIvAndTag.begin() + ivLen);
    size_t cipherOnlyLen = ciphertextWithIvAndTag.size() - ivLen - tagLen;
    std::vector<uint8_t> cipherOnly(ciphertextWithIvAndTag.begin() + ivLen, ciphertextWithIvAndTag.begin() + ivLen + cipherOnlyLen);
    std::vector<uint8_t> tag(ciphertextWithIvAndTag.end() - tagLen, ciphertextWithIvAndTag.end());

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    std::vector<uint8_t> plaintext(cipherOnlyLen);
    int outlen = 0;

    if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr)) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    if (1 != EVP_DecryptInit_ex(ctx, nullptr, nullptr, key.data(), iv.data())) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    if (cipherOnlyLen > 0) {
        if (1 != EVP_DecryptUpdate(ctx, plaintext.data(), &outlen, cipherOnly.data(), (int)cipherOnlyLen)) {
            EVP_CIPHER_CTX_free(ctx);
            return {};
        }
    }

    // set expected tag
    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, (int)tagLen, (void*)tag.data());

    int ret = EVP_DecryptFinal_ex(ctx, plaintext.data() + outlen, &outlen);
    if (ret <= 0) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    EVP_CIPHER_CTX_free(ctx);
    return plaintext;
}
