// Unit tests for the radio link logic (lib/control/src/link.h).
// Run on the PC: `pio test -e native`.

#include <unity.h>

#include "link.h"

using namespace flagship::control;

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- LinkStats

static void test_stats_count_received_without_loss() {
    LinkStats stats;
    for (uint16_t seq = 0; seq < 50; ++seq) {
        stats.onPacket(seq);
    }
    TEST_ASSERT_TRUE(stats.update(1000));
    TEST_ASSERT_EQUAL_UINT16(50, stats.lastSecond().received);
    TEST_ASSERT_EQUAL_UINT16(0, stats.lastSecond().lost);
}

static void test_stats_count_gaps_as_lost() {
    LinkStats stats;
    stats.onPacket(10);
    stats.onPacket(11);
    stats.onPacket(14);  // 12, 13 lost
    stats.onPacket(20);  // 15..19 lost
    stats.update(1000);
    TEST_ASSERT_EQUAL_UINT16(4, stats.lastSecond().received);
    TEST_ASSERT_EQUAL_UINT16(7, stats.lastSecond().lost);
}

static void test_stats_window_closes_only_after_one_second() {
    LinkStats stats;
    stats.update(0);
    stats.onPacket(1);
    TEST_ASSERT_FALSE(stats.update(999));
    TEST_ASSERT_TRUE(stats.update(1000));
    TEST_ASSERT_EQUAL_UINT16(1, stats.lastSecond().received);
    // Next window starts empty.
    TEST_ASSERT_TRUE(stats.update(2000));
    TEST_ASSERT_EQUAL_UINT16(0, stats.lastSecond().received);
}

static void test_stats_sequence_wrap_around() {
    LinkStats stats;
    stats.onPacket(65534);
    stats.onPacket(65535);
    stats.onPacket(1);  // 0 lost
    stats.update(1000);
    TEST_ASSERT_EQUAL_UINT16(1, stats.lastSecond().lost);
}

static void test_stats_ignore_restart_and_duplicates() {
    LinkStats stats;
    stats.onPacket(5000);
    stats.onPacket(5000);  // duplicate
    stats.onPacket(0);     // sender restarted
    stats.onPacket(1);
    stats.update(1000);
    TEST_ASSERT_EQUAL_UINT16(3, stats.lastSecond().received);
    TEST_ASSERT_EQUAL_UINT16(0, stats.lastSecond().lost);
}

// ---------------------------------------------------------------- FlightControl

static constexpr uint32_t kTimeout = 500;

static void test_failsafe_before_first_packet() {
    FlightControl fc(kTimeout);
    const FlightOutputs out = fc.outputs(0);
    TEST_ASSERT_TRUE(out.failsafe);
    TEST_ASSERT_EQUAL_UINT16(0, out.throttle);
    TEST_ASSERT_EQUAL_INT16(0, out.elevator);
    TEST_ASSERT_EQUAL_INT16(0, out.rudder);
}

static void test_commands_pass_through_when_armed_from_zero() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 0, true, 100);  // armed at zero throttle -> interlock released
    fc.onCommand(300, -200, 500, true, 120);
    const FlightOutputs out = fc.outputs(130);
    TEST_ASSERT_FALSE(out.failsafe);
    TEST_ASSERT_EQUAL_INT16(300, out.elevator);
    TEST_ASSERT_EQUAL_INT16(-200, out.rudder);
    TEST_ASSERT_EQUAL_UINT16(500, out.throttle);
}

static void test_motor_off_when_disarmed() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 0, true, 100);
    fc.onCommand(0, 0, 500, false, 120);
    TEST_ASSERT_EQUAL_UINT16(0, fc.outputs(130).throttle);
    TEST_ASSERT_FALSE(fc.outputs(130).motorEnabled);
}

static void test_interlock_blocks_arming_with_throttle_up() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 600, true, 100);  // first packet already at 60 %
    TEST_ASSERT_EQUAL_UINT16(0, fc.outputs(110).throttle);
    fc.onCommand(0, 0, 0, true, 120);  // throttle back to zero -> released
    fc.onCommand(0, 0, 600, true, 140);
    TEST_ASSERT_EQUAL_UINT16(600, fc.outputs(150).throttle);
}

static void test_link_loss_triggers_failsafe() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 0, true, 100);
    fc.onCommand(800, 800, 700, true, 200);
    TEST_ASSERT_FALSE(fc.outputs(200 + kTimeout).failsafe);
    const FlightOutputs out = fc.outputs(200 + kTimeout + 1);
    TEST_ASSERT_TRUE(out.failsafe);
    TEST_ASSERT_EQUAL_UINT16(0, out.throttle);
    TEST_ASSERT_EQUAL_INT16(0, out.elevator);
    TEST_ASSERT_EQUAL_INT16(0, out.rudder);
}

static void test_motor_resumes_after_short_link_loss() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 0, true, 100);
    fc.onCommand(0, 0, 400, true, 200);
    TEST_ASSERT_TRUE(fc.outputs(1000).failsafe);
    fc.onCommand(0, 0, 400, true, 1100);  // link back, still armed
    TEST_ASSERT_EQUAL_UINT16(400, fc.outputs(1110).throttle);
}

static void test_values_from_radio_are_clamped() {
    FlightControl fc(kTimeout);
    fc.onCommand(0, 0, 0, true, 100);
    fc.onCommand(5000, -5000, 60000, true, 110);
    const FlightOutputs out = fc.outputs(120);
    TEST_ASSERT_EQUAL_INT16(1000, out.elevator);
    TEST_ASSERT_EQUAL_INT16(-1000, out.rudder);
    TEST_ASSERT_EQUAL_UINT16(1000, out.throttle);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_stats_count_received_without_loss);
    RUN_TEST(test_stats_count_gaps_as_lost);
    RUN_TEST(test_stats_window_closes_only_after_one_second);
    RUN_TEST(test_stats_sequence_wrap_around);
    RUN_TEST(test_stats_ignore_restart_and_duplicates);
    RUN_TEST(test_failsafe_before_first_packet);
    RUN_TEST(test_commands_pass_through_when_armed_from_zero);
    RUN_TEST(test_motor_off_when_disarmed);
    RUN_TEST(test_interlock_blocks_arming_with_throttle_up);
    RUN_TEST(test_link_loss_triggers_failsafe);
    RUN_TEST(test_motor_resumes_after_short_link_loss);
    RUN_TEST(test_values_from_radio_are_clamped);
    return UNITY_END();
}
