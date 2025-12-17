# Twinx Cryptography Specification

## Key Derivation
- Algorithm: PBKDF2 with HMAC-SHA256
- Iterations: 100,000
- Key Length: 256 bits (32 bytes)

## Encryption
- Algorithm: AES-256-GCM
- Mode: Galois/Counter Mode for authenticated encryption

## Salt Generation
- Random 16-byte salt per session
- Generated using cryptographically secure random number generator

## Authentication Flow
1. Client sends AUTH_REQUEST with device ID
2. Server responds with salt
3. Client derives key from password + salt
4. Client sends encrypted challenge
5. Server verifies and responds with AUTH_RESPONSE
