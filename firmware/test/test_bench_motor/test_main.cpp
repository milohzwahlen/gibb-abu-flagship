// Unit tests for the bench motor safety rules (lib/control/src/bench_motor.h).
// Run on the PC: `pio test -e native`.

#include <unity.h>

#include "bench_motor.h"

using flagship::control::BenchMotor;

void setUp() {}
void tearDown() {}

static constexpr uint32_t kHoldMs = 15000;

static void test_starts_disarmed_with_zero_throttle() {
    BenchMotor motor(kHoldMs);
    TEST_ASSERT_FALSE(motor.armed());
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(0));
}

static void test_throttle_keys_ignored_when_disarmed() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('3', 100);
    TEST_ASSERT_FALSE(motor.armed());
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(100));
}

static void test_arm_starts_at_zero_then_number_sets_throttle() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 100);
    TEST_ASSERT_TRUE(motor.armed());
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(100));
    motor.handleKey('1', 200);
    TEST_ASSERT_EQUAL_UINT16(100, motor.throttle(200));
    motor.handleKey('3', 300);
    TEST_ASSERT_EQUAL_UINT16(300, motor.throttle(300));
}

static void test_throttle_never_above_limit() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 0);
    motor.handleKey('9', 10);  // not a throttle key -> stop
    TEST_ASSERT_FALSE(motor.armed());
    motor.handleKey('a', 20);
    motor.handleKey('3', 30);
    TEST_ASSERT_TRUE(motor.throttle(30) <= BenchMotor::kMaxThrottle);
}

static void test_any_other_key_stops_and_disarms() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 0);
    motor.handleKey('2', 10);
    motor.handleKey(' ', 20);
    TEST_ASSERT_FALSE(motor.armed());
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(20));
    // Re-arming does not bring back the old throttle.
    motor.handleKey('a', 30);
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(30));
}

static void test_line_endings_do_not_stop_the_motor() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 0);
    motor.handleKey('2', 10);
    motor.handleKey('\r', 11);
    motor.handleKey('\n', 12);
    TEST_ASSERT_EQUAL_UINT16(200, motor.throttle(12));
}

static void test_hold_timeout_stops_motor() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 1000);
    motor.handleKey('2', 1000);
    TEST_ASSERT_EQUAL_UINT16(200, motor.throttle(1000 + kHoldMs));      // still valid
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(1000 + kHoldMs + 1));    // expired
    TEST_ASSERT_FALSE(motor.armed());                                    // stays off
    TEST_ASSERT_EQUAL_UINT16(0, motor.throttle(1000 + kHoldMs + 2));
}

static void test_repeating_key_keeps_motor_running() {
    BenchMotor motor(kHoldMs);
    motor.handleKey('a', 0);
    motor.handleKey('1', 0);
    motor.handleKey('1', 10000);
    TEST_ASSERT_EQUAL_UINT16(100, motor.throttle(20000));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_disarmed_with_zero_throttle);
    RUN_TEST(test_throttle_keys_ignored_when_disarmed);
    RUN_TEST(test_arm_starts_at_zero_then_number_sets_throttle);
    RUN_TEST(test_throttle_never_above_limit);
    RUN_TEST(test_any_other_key_stops_and_disarms);
    RUN_TEST(test_line_endings_do_not_stop_the_motor);
    RUN_TEST(test_hold_timeout_stops_motor);
    RUN_TEST(test_repeating_key_keeps_motor_running);
    return UNITY_END();
}
