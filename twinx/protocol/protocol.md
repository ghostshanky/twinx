# Twinx Protocol Specification

## Overview
Twinx uses a local-network, bidirectional communication protocol for secure remote access between Windows PC and Android devices.

## Device Discovery (UDP)
- **Port**: 45678
- **Broadcast Interval**: 2 seconds
- **Payload**: JSON, plaintext (discovery only)

```json
{
  "type": "DISCOVER",
  "deviceId": "UUID",
  "deviceName": "Kunal-PC",
  "platform": "WINDOWS"
}
```

## Secure Channel (TCP)
- **Port**: 45679
- **Encryption**: AES-256-GCM
- **Key Derivation**: PBKDF2 (Password + Salt)

## Message Header (Binary – All TCP messages)
```c
struct MessageHeader {
    uint16_t type;
    uint32_t length;
};
```

## Message Types
```c
enum MessageType {
    AUTH_REQUEST = 1,
    AUTH_RESPONSE = 2,
    HEARTBEAT = 3,
    COMMAND = 4,
    STREAM_FRAME = 5
};
