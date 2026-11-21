#include "protocol.h"

#include <cstring>

namespace flagship::protocol {

uint16_t crc16(const uint8_t* data, std::size_t length) {
    uint16_t crc = 0xFFFF;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

namespace {

// The CRC covers every byte of the packet except the CRC field itself (always last).
template <typename Packet>
uint16_t computeCrc(const Packet& packet) {
    return crc16(reinterpret_cast<const uint8_t*>(&packet), sizeof(Packet) - sizeof(uint16_t));
}

template <typename Packet>
void sealImpl(Packet& packet, MessageType type, uint16_t sequence) {
    packet.header.version = kVersion;
    packet.header.type = static_cast<uint8_t>(type);
    packet.header.sequence = sequence;
    packet.crc = computeCrc(packet);
}

template <typename Packet>
bool decodeImpl(const uint8_t* data, std::size_t length, MessageType type, Packet& out) {
    if (data == nullptr || length != sizeof(Packet)) {
        return false;
    }
    Packet candidate;
    std::memcpy(&candidate, data, sizeof(Packet));  // copy first: `data` may be unaligned
    if (candidate.header.version != kVersion ||
        candidate.header.type != static_cast<uint8_t>(type) ||
        candidate.crc != computeCrc(candidate)) {
        return false;
    }
    out = candidate;
    return true;
}

}  // namespace

void seal(ControlPacket& packet, uint16_t sequence) {
    sealImpl(packet, MessageType::Control, sequence);
}

void seal(TelemetryPacket& packet, uint16_t sequence) {
    sealImpl(packet, MessageType::Telemetry, sequence);
}

bool decode(const uint8_t* data, std::size_t length, ControlPacket& out) {
    return decodeImpl(data, length, MessageType::Control, out);
}

bool decode(const uint8_t* data, std::size_t length, TelemetryPacket& out) {
    return decodeImpl(data, length, MessageType::Telemetry, out);
}

uint16_t lostBetween(uint16_t lastSequence, uint16_t currentSequence) {
    // Unsigned arithmetic wraps around automatically: 65535 -> 0 gives a difference of 1.
    const uint16_t difference = static_cast<uint16_t>(currentSequence - lastSequence);
    return difference == 0 ? 0 : static_cast<uint16_t>(difference - 1);
}

}  // namespace flagship::protocol
