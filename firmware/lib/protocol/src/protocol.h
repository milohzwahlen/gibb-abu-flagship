// Radio protocol between the ground station and the flagship.
//
// Both boards talk via ESP-NOW: a Wi-Fi based protocol from Espressif that sends small
// packets (max. 250 bytes) directly from one ESP32 to another, without a router.
//
// This header is shared by both firmwares, so both always agree on the packet layout.
// It contains no Arduino code and is unit tested on the PC (test/test_protocol).
//
// Every packet starts with a Header and ends with a CRC-16 checksum. The receiver
// recomputes the checksum; if it does not match, the packet was corrupted and is
// dropped. The sequence number lets the receiver count lost packets (range tests).

#pragma once

#include <cstddef>
#include <cstdint>

namespace flagship::protocol {

// Increase whenever a packet layout changes. Packets with another version are rejected,
// so an old firmware on one board cannot misinterpret data from a newer one.
constexpr uint8_t kVersion = 3;  // v2: controlPacketsReceived, v3: GPS position + fix type

// Wi-Fi channel (1..13) used by both boards. They must be on the same channel to hear
// each other. If a range test shows a lot of interference (e.g. a busy Wi-Fi network
// on channel 1), try 6 or 11 - and change it here, so both firmwares get it.
constexpr uint8_t kRadioChannel = 1;

// Send rates.
constexpr uint32_t kControlIntervalMs = 20;     // 50 packets per second
constexpr uint32_t kTelemetryIntervalMs = 100;  // 10 packets per second

enum class MessageType : uint8_t {
    Control = 1,    // ground -> flagship, sent ~50 times per second
    Telemetry = 2,  // flagship -> ground, sent ~10 times per second
};

// Bit flags in ControlPacket::flags.
enum ControlFlags : uint8_t {
    kFlagArmed = 1u << 0,          // motor may run; when cleared, throttle is forced to 0
    kFlagStabilisation = 1u << 1,  // automatic stabilisation on/off (for the comparison flights)
};

// Bit flags in TelemetryPacket::flags: what the flagship is actually doing.
enum TelemetryFlags : uint8_t {
    kTelemetryArmed = 1u << 0,          // echo: ground station says armed
    kTelemetryStabilisation = 1u << 1,  // echo: stabilisation requested
    kTelemetryMotorEnabled = 1u << 2,   // interlock released (armed with throttle 0 seen)
    kTelemetryFailsafe = 1u << 3,       // no control packet for kLinkTimeoutMs
    kTelemetryImuOk = 1u << 4,          // IMU answers and the attitude is valid
    kTelemetryBaroOk = 1u << 5,         // barometer answers and the altitude is valid
    kTelemetryGpsFix = 1u << 6,         // GPS has a good 3D fix (position/speed valid)
    kTelemetryStabActive = 1u << 7,     // stabilisation really running (requested, IMU ok,
                                        // no failsafe) - out_* are then the PID's output
};

// The packets are "packed": no padding bytes between fields, so the byte layout is
// identical on every compiler. Values are little-endian (native on ESP32 and PCs).
#pragma pack(push, 1)

struct Header {
    uint8_t version;    // kVersion
    uint8_t type;       // MessageType
    uint16_t sequence;  // increases by 1 per packet, wraps around at 65535
};

// Stick commands from the ground station.
// Surfaces: -1000 (full left/down) .. 0 (neutral) .. +1000 (full right/up).
// Throttle: 0 (off) .. 1000 (full).
struct ControlPacket {
    Header header;
    int16_t elevator;
    int16_t rudder;
    uint16_t throttle;
    uint8_t flags;  // ControlFlags
    uint16_t crc;   // CRC-16 over all previous bytes
};

// Measurements from the flagship, sent 10 times per second.
// Units are chosen so that integers are precise enough (no floats on the radio).
struct TelemetryPacket {
    Header header;
    uint32_t uptimeMs;           // time since boot
    int16_t rollCentiDeg;        // attitude, 0.01 degree
    int16_t pitchCentiDeg;
    int16_t rollRateDeciDps;     // rotation rates, 0.1 degree per second
    int16_t pitchRateDeciDps;
    int16_t yawRateDeciDps;
    int32_t altitudeCm;          // barometric altitude relative to the take-off point
    uint16_t groundSpeedCmS;     // GPS ground speed
    int32_t distanceFromHomeCm;  // GPS distance from the take-off point
    uint8_t gpsSatellites;
    uint8_t gpsFixType;          // 0 = no fix, 2 = 2D, 3 = 3D
    int32_t latitudeE7;          // GPS position in 1e-7 degrees (for the flight path)
    int32_t longitudeE7;
    int8_t linkRssiDbm;          // signal strength of the received control packets
    uint16_t controlPacketsReceived; // valid control packets received during the last second
    uint16_t controlPacketsLost; // lost control packets during the last second
    int16_t elevatorOut;         // what the flagship actually sends to the servos
    int16_t rudderOut;
    uint16_t throttleOut;
    uint8_t flags;               // TelemetryFlags
    uint16_t crc;
};

#pragma pack(pop)

static_assert(sizeof(ControlPacket) == 13, "ControlPacket layout changed - bump kVersion");
static_assert(sizeof(TelemetryPacket) <= 250, "ESP-NOW payload is limited to 250 bytes");

// CRC-16/CCITT-FALSE (polynomial 0x1021, start value 0xFFFF).
uint16_t crc16(const uint8_t* data, std::size_t length);

// Fills in version, type and sequence, then computes the CRC. Call right before sending.
void seal(ControlPacket& packet, uint16_t sequence);
void seal(TelemetryPacket& packet, uint16_t sequence);

// Checks length, version, type and CRC of received bytes.
// Returns true and copies the packet into `out` only if everything is valid.
bool decode(const uint8_t* data, std::size_t length, ControlPacket& out);
bool decode(const uint8_t* data, std::size_t length, TelemetryPacket& out);

// Number of packets missed between two sequence numbers (handles wrap-around).
// Example: last = 10, current = 13 -> 2 lost (11 and 12).
uint16_t lostBetween(uint16_t lastSequence, uint16_t currentSequence);

}  // namespace flagship::protocol
