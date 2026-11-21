// Unit tests for lib/protocol. Run on the PC: `pio test -e native`.

#include <unity.h>

#include <cstring>

#include "protocol.h"

using namespace flagship::protocol;

void setUp() {}
void tearDown() {}

static void test_crc16_matches_reference_value() {
    // Standard check value for CRC-16/CCITT-FALSE over the ASCII string "123456789".
    const char* text = "123456789";
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc16(reinterpret_cast<const uint8_t*>(text), 9));
}

static void test_control_packet_roundtrip() {
    ControlPacket sent{};
    sent.elevator = -250;
    sent.rudder = 900;
    sent.throttle = 420;
    sent.flags = kFlagArmed | kFlagStabilisation;
    seal(sent, 1234);

    ControlPacket received{};
    TEST_ASSERT_TRUE(decode(reinterpret_cast<const uint8_t*>(&sent), sizeof(sent), received));
    TEST_ASSERT_EQUAL_UINT8(kVersion, received.header.version);
    TEST_ASSERT_EQUAL_UINT16(1234, received.header.sequence);
    TEST_ASSERT_EQUAL_INT16(-250, received.elevator);
    TEST_ASSERT_EQUAL_INT16(900, received.rudder);
    TEST_ASSERT_EQUAL_UINT16(420, received.throttle);
    TEST_ASSERT_EQUAL_UINT8(kFlagArmed | kFlagStabilisation, received.flags);
}

static void test_telemetry_packet_roundtrip() {
    TelemetryPacket sent{};
    sent.uptimeMs = 123456;
    sent.altitudeCm = -150;
    sent.linkRssiDbm = -67;
    seal(sent, 7);

    TelemetryPacket received{};
    TEST_ASSERT_TRUE(decode(reinterpret_cast<const uint8_t*>(&sent), sizeof(sent), received));
    TEST_ASSERT_EQUAL_UINT32(123456, received.uptimeMs);
    TEST_ASSERT_EQUAL_INT32(-150, received.altitudeCm);
    TEST_ASSERT_EQUAL_INT8(-67, received.linkRssiDbm);
}

static void test_corrupted_packet_is_rejected() {
    ControlPacket sent{};
    sent.throttle = 500;
    seal(sent, 1);

    uint8_t bytes[sizeof(sent)];
    std::memcpy(bytes, &sent, sizeof(sent));
    bytes[6] ^= 0x01;  // flip one bit somewhere in the payload

    ControlPacket received{};
    TEST_ASSERT_FALSE(decode(bytes, sizeof(bytes), received));
}

static void test_wrong_length_is_rejected() {
    ControlPacket sent{};
    seal(sent, 1);
    ControlPacket received{};
    TEST_ASSERT_FALSE(decode(reinterpret_cast<const uint8_t*>(&sent), sizeof(sent) - 1, received));
    TEST_ASSERT_FALSE(decode(nullptr, sizeof(sent), received));
}

static void test_wrong_version_or_type_is_rejected() {
    ControlPacket sent{};
    seal(sent, 1);
    sent.header.version = kVersion + 1;
    sent.crc = crc16(reinterpret_cast<const uint8_t*>(&sent), sizeof(sent) - 2);  // valid CRC
    ControlPacket received{};
    TEST_ASSERT_FALSE(decode(reinterpret_cast<const uint8_t*>(&sent), sizeof(sent), received));

    // A telemetry packet must never be accepted as a control packet and vice versa.
    TelemetryPacket telemetry{};
    seal(telemetry, 1);
    TEST_ASSERT_FALSE(decode(reinterpret_cast<const uint8_t*>(&telemetry), sizeof(telemetry), received));
}

static void test_lost_packets_are_counted() {
    TEST_ASSERT_EQUAL_UINT16(0, lostBetween(10, 11));
    TEST_ASSERT_EQUAL_UINT16(2, lostBetween(10, 13));
    TEST_ASSERT_EQUAL_UINT16(0, lostBetween(65535, 0));  // wrap-around
    TEST_ASSERT_EQUAL_UINT16(1, lostBetween(65535, 1));
    TEST_ASSERT_EQUAL_UINT16(0, lostBetween(5, 5));      // duplicate
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_crc16_matches_reference_value);
    RUN_TEST(test_control_packet_roundtrip);
    RUN_TEST(test_telemetry_packet_roundtrip);
    RUN_TEST(test_corrupted_packet_is_rejected);
    RUN_TEST(test_wrong_length_is_rejected);
    RUN_TEST(test_wrong_version_or_type_is_rejected);
    RUN_TEST(test_lost_packets_are_counted);
    return UNITY_END();
}
