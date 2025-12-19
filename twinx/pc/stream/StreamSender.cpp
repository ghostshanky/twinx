#include "StreamSender.h"
#include "../core/network/SecureChannel.h"
#include "../../protocol/message_types.h"
#include <cstring>

void StreamSender::sendFrame(
    SecureChannel& channel,
    const std::vector<uint8_t>& h264
) {
    // Build message: [MessageHeader][payload]
    MessageHeader header;
    header.type = STREAM_FRAME;
    header.length = (uint32_t)h264.size();

    std::vector<uint8_t> packet;
    packet.resize(sizeof(MessageHeader) + h264.size());
    memcpy(packet.data(), &header, sizeof(MessageHeader));
    if (!h264.empty()) memcpy(packet.data() + sizeof(MessageHeader), h264.data(), h264.size());

    // Use SecureChannel to encrypt+send the framed packet
    channel.sendEncrypted(packet);
}
