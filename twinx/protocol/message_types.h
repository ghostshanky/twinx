#pragma once

#include <cstdint>

enum MessageType : uint16_t {
    AUTH_REQUEST = 1,
    AUTH_RESPONSE = 2,
    HEARTBEAT = 3,
    COMMAND = 4,
    STREAM_FRAME = 5
};

struct MessageHeader {
    uint16_t type;
    uint32_t length;
};
