#pragma once
#include <vector>
#include <cstdint>

class SecureChannel;

namespace StreamSender {
    // Send a H.264 wrapped as a STREAM_FRAME message via the provided channel.
    void sendFrame(SecureChannel& channel, const std::vector<uint8_t>& h264);
}
