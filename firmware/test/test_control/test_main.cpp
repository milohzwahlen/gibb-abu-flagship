// Unit tests for lib/control. Run on the PC: `pio test -e native`.

#include <unity.h>

#include "control.h"

using namespace flagship::control;

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- axisToCommand

static void test_axis_center_and_deadband_give_zero() {
    AxisCalibration c;  // center 2048, deadband 80
    TEST_ASSERT_EQUAL_INT16(0, axisToCommand(2048, c));
    TEST_ASSERT_EQUAL_INT16(0, axisToCommand(2048 + 80, c));
    TEST_ASSERT_EQUAL_INT16(0, axisToCommand(2048 - 80, c));
}

static void test_axis_extremes_give_full_command() {
    AxisCalibration c;
    TEST_ASSERT_EQUAL_INT16(1000, axisToCommand(4095, c));
    TEST_ASSERT_EQUAL_INT16(-1000, axisToCommand(0, c));
}

static void test_axis_is_clamped_outside_calibration() {
    AxisCalibration c;
    c.minimum = 200;
    c.maximum = 3900;
    TEST_ASSERT_EQUAL_INT16(1000, axisToCommand(4095, c));
    TEST_ASSERT_EQUAL_INT16(-1000, axisToCommand(0, c));
}

static void test_axis_halfway_gives_about_half() {
    AxisCalibration c;
    c.deadband = 0;
    const int16_t up = axisToCommand(2048 + (4095 - 2048) / 2, c);
    TEST_ASSERT_INT16_WITHIN(5, 500, up);
}

static void test_axis_inverted() {
    AxisCalibration c;
    c.inverted = true;
    TEST_ASSERT_EQUAL_INT16(-1000, axisToCommand(4095, c));
}

static void test_axis_asymmetric_center() {
    // A real stick might rest at 1900. Both directions must still reach full scale.
    AxisCalibration c;
    c.center = 1900;
    TEST_ASSERT_EQUAL_INT16(0, axisToCommand(1900, c));
    TEST_ASSERT_EQUAL_INT16(1000, axisToCommand(4095, c));
    TEST_ASSERT_EQUAL_INT16(-1000, axisToCommand(0, c));
}

// ---------------------------------------------------------------- pulses

static void test_surface_pulses() {
    TEST_ASSERT_EQUAL_UINT16(1500, surfaceToPulseUs(0));
    TEST_ASSERT_EQUAL_UINT16(2000, surfaceToPulseUs(1000));
    TEST_ASSERT_EQUAL_UINT16(1000, surfaceToPulseUs(-1000));
    TEST_ASSERT_EQUAL_UINT16(2000, surfaceToPulseUs(5000));   // clamped
    TEST_ASSERT_EQUAL_UINT16(1000, surfaceToPulseUs(-5000));  // clamped
}

static void test_throttle_pulses() {
    TEST_ASSERT_EQUAL_UINT16(1000, throttleToPulseUs(0));
    TEST_ASSERT_EQUAL_UINT16(1500, throttleToPulseUs(500));
    TEST_ASSERT_EQUAL_UINT16(2000, throttleToPulseUs(1000));
    TEST_ASSERT_EQUAL_UINT16(2000, throttleToPulseUs(65000));  // clamped
}

// ---------------------------------------------------------------- IncrementalThrottle

static void test_throttle_rises_and_holds() {
    IncrementalThrottle t(2000);  // full stick: 0 -> 1000 in 2 s
    TEST_ASSERT_EQUAL_UINT16(500, t.update(1000, 1000));  // 1 s full up -> half
    TEST_ASSERT_EQUAL_UINT16(500, t.update(0, 5000));     // stick centred -> holds
}

static void test_throttle_is_limited() {
    IncrementalThrottle t(2000);
    TEST_ASSERT_EQUAL_UINT16(1000, t.update(1000, 10000));
    TEST_ASSERT_EQUAL_UINT16(0, t.update(-1000, 10000));
}

static void test_throttle_reset() {
    IncrementalThrottle t(2000);
    t.update(1000, 1000);
    t.reset();
    TEST_ASSERT_EQUAL_UINT16(0, t.value());
}

// ---------------------------------------------------------------- LinkWatchdog

static void test_watchdog_lost_before_first_packet() {
    LinkWatchdog w(500);
    TEST_ASSERT_TRUE(w.isLost(0));
    TEST_ASSERT_TRUE(w.isLost(100000));
}

static void test_watchdog_timeout() {
    LinkWatchdog w(500);
    w.onPacket(1000);
    TEST_ASSERT_FALSE(w.isLost(1000));
    TEST_ASSERT_FALSE(w.isLost(1500));
    TEST_ASSERT_TRUE(w.isLost(1501));
}

static void test_watchdog_survives_millis_overflow() {
    LinkWatchdog w(500);
    w.onPacket(0xFFFFFF00u);
    TEST_ASSERT_FALSE(w.isLost(0x00000010u));  // 0x110 = 272 ms later, after the wrap
    TEST_ASSERT_TRUE(w.isLost(0x00000300u));   // 0x400 = 1024 ms later
}

// ---------------------------------------------------------------- PID

static void test_pid_proportional_only() {
    PidGains g;
    g.kp = 2.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, pid.update(10.0f, 0.01f));
}

static void test_pid_output_is_clamped() {
    PidGains g;
    g.kp = 100.0f;
    g.outputLimit = 300.0f;
    Pid pid(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 300.0f, pid.update(10.0f, 0.01f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -300.0f, pid.update(-10.0f, 0.01f));
}

static void test_pid_integral_accumulates_and_is_limited() {
    PidGains g;
    g.ki = 1.0f;
    g.integralLimit = 5.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, pid.update(1.0f, 1.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, pid.update(1.0f, 1.0f));
    for (int i = 0; i < 10; ++i) {
        pid.update(1.0f, 1.0f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, pid.update(1.0f, 1.0f));  // anti wind-up
}

static void test_pid_derivative_reacts_to_change() {
    PidGains g;
    g.kd = 1.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.update(0.0f, 0.1f));   // first call: no D
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, pid.update(1.0f, 0.1f));  // +1 in 0.1 s
}

static void test_pid_reset_clears_state() {
    PidGains g;
    g.ki = 1.0f;
    g.integralLimit = 100.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    pid.update(5.0f, 1.0f);
    pid.reset();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.update(0.0f, 1.0f));
}

// ---------------------------------------------------------------- pulseUsToDuty

static void test_duty_for_standard_pulses_at_50hz_14bit() {
    // 50 Hz -> 20000 us period, 14 bit -> 16384 steps.
    TEST_ASSERT_EQUAL_UINT32(819, pulseUsToDuty(1000, 20000, 14));   // 819.2
    TEST_ASSERT_EQUAL_UINT32(1229, pulseUsToDuty(1500, 20000, 14));  // 1228.8
    TEST_ASSERT_EQUAL_UINT32(1638, pulseUsToDuty(2000, 20000, 14));  // 1638.4
}

static void test_duty_edge_cases() {
    TEST_ASSERT_EQUAL_UINT32(0, pulseUsToDuty(0, 20000, 14));
    TEST_ASSERT_EQUAL_UINT32(16384, pulseUsToDuty(30000, 20000, 14));  // longer than period
    TEST_ASSERT_EQUAL_UINT32(0, pulseUsToDuty(1500, 0, 14));           // invalid period
}

// ---------------------------------------------------------------- triangleWave

static void test_triangle_wave_key_points() {
    TEST_ASSERT_EQUAL_INT16(0, triangleWave(0, 4000));
    TEST_ASSERT_EQUAL_INT16(500, triangleWave(500, 4000));
    TEST_ASSERT_EQUAL_INT16(1000, triangleWave(1000, 4000));
    TEST_ASSERT_EQUAL_INT16(0, triangleWave(2000, 4000));
    TEST_ASSERT_EQUAL_INT16(-1000, triangleWave(3000, 4000));
    TEST_ASSERT_EQUAL_INT16(-500, triangleWave(3500, 4000));
}

static void test_triangle_wave_repeats() {
    TEST_ASSERT_EQUAL_INT16(triangleWave(1234, 4000), triangleWave(1234 + 3 * 4000, 4000));
    TEST_ASSERT_EQUAL_INT16(0, triangleWave(1000, 0));  // invalid period -> neutral
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_duty_for_standard_pulses_at_50hz_14bit);
    RUN_TEST(test_duty_edge_cases);
    RUN_TEST(test_triangle_wave_key_points);
    RUN_TEST(test_triangle_wave_repeats);
    RUN_TEST(test_axis_center_and_deadband_give_zero);
    RUN_TEST(test_axis_extremes_give_full_command);
    RUN_TEST(test_axis_is_clamped_outside_calibration);
    RUN_TEST(test_axis_halfway_gives_about_half);
    RUN_TEST(test_axis_inverted);
    RUN_TEST(test_axis_asymmetric_center);
    RUN_TEST(test_surface_pulses);
    RUN_TEST(test_throttle_pulses);
    RUN_TEST(test_throttle_rises_and_holds);
    RUN_TEST(test_throttle_is_limited);
    RUN_TEST(test_throttle_reset);
    RUN_TEST(test_watchdog_lost_before_first_packet);
    RUN_TEST(test_watchdog_timeout);
    RUN_TEST(test_watchdog_survives_millis_overflow);
    RUN_TEST(test_pid_proportional_only);
    RUN_TEST(test_pid_output_is_clamped);
    RUN_TEST(test_pid_integral_accumulates_and_is_limited);
    RUN_TEST(test_pid_derivative_reacts_to_change);
    RUN_TEST(test_pid_reset_clears_state);
    return UNITY_END();
}
