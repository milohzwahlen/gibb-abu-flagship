// Unit tests for the stabilisation (lib/control/src/stabiliser.h) and the PID variant
// with measured rate (control.h). Run on the PC: `pio test -e native`.

#include <unity.h>

#include "control.h"
#include "stabiliser.h"

using namespace flagship::control;

void setUp() {}
void tearDown() {}

// P only, so the expected numbers are easy to check by hand.
static StabiliserConfig pOnlyConfig() {
    StabiliserConfig c;
    c.pitch.kp = 20.0f;
    c.pitch.outputLimit = 1000.0f;
    c.roll.kp = 25.0f;
    c.roll.outputLimit = 1000.0f;
    c.maxPitchDeg = 20.0f;
    c.maxRollDeg = 30.0f;
    return c;
}

static StabiliserInput level() {
    StabiliserInput in;
    in.dtS = 0.005f;
    return in;
}

// ---------------------------------------------------------------- Pid::updateWithRate

static void test_pid_rate_damps_against_movement() {
    PidGains g;
    g.kd = 2.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    // No error, but the measurement increases at 10 /s -> D pushes back: -20.
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -20.0f, pid.updateWithRate(0.0f, 10.0f, 0.01f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, pid.updateWithRate(0.0f, -10.0f, 0.01f));
}

static void test_pid_rate_no_kick_when_setpoint_jumps() {
    PidGains g;
    g.kp = 1.0f;
    g.kd = 5.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    pid.updateWithRate(0.0f, 0.0f, 0.01f);
    // Error jumps from 0 to 10 (stick moved), plane not moving yet: only P reacts.
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, pid.updateWithRate(10.0f, 0.0f, 0.01f));
}

static void test_pid_rate_ignores_zero_dt() {
    PidGains g;
    g.kp = 1.0f;
    g.outputLimit = 1000.0f;
    Pid pid(g);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.updateWithRate(10.0f, 0.0f, 0.0f));
}

// ---------------------------------------------------------------- active?

static void test_active_only_when_requested_imu_ok_and_link_ok() {
    TEST_ASSERT_TRUE(stabilisationActive(true, true, false));
    TEST_ASSERT_FALSE(stabilisationActive(false, true, false));  // pilot switched off
    TEST_ASSERT_FALSE(stabilisationActive(true, false, false));  // IMU missing
    TEST_ASSERT_FALSE(stabilisationActive(true, true, true));    // failsafe
}

// ---------------------------------------------------------------- Stabiliser

static void test_level_plane_sticks_centred_gives_neutral() {
    Stabiliser s(pOnlyConfig());
    const StabiliserOutput out = s.update(level());
    TEST_ASSERT_EQUAL_INT16(0, out.elevator);
    TEST_ASSERT_EQUAL_INT16(0, out.rudder);
}

static void test_nose_down_gives_up_elevator() {
    Stabiliser s(pOnlyConfig());
    StabiliserInput in = level();
    in.pitchDeg = -10.0f;  // nose 10 deg down, wanted: level
    const StabiliserOutput out = s.update(in);
    TEST_ASSERT_EQUAL_INT16(200, out.elevator);  // 20 per degree, positive = nose up
    TEST_ASSERT_EQUAL_INT16(0, out.rudder);
}

static void test_right_wing_down_gives_left_rudder() {
    Stabiliser s(pOnlyConfig());
    StabiliserInput in = level();
    in.rollDeg = 10.0f;  // right wing down
    const StabiliserOutput out = s.update(in);
    TEST_ASSERT_EQUAL_INT16(-250, out.rudder);  // negative = nose left -> rolls back left
    TEST_ASSERT_EQUAL_INT16(0, out.elevator);
}

static void test_sticks_set_wanted_angles() {
    Stabiliser s(pOnlyConfig());
    StabiliserInput in = level();
    in.elevatorStick = 500;   // half stick = 10 deg nose up wanted
    in.rudderStick = -1000;   // full left = 30 deg left bank wanted
    in.pitchDeg = 10.0f;
    in.rollDeg = -30.0f;      // plane is exactly there
    const StabiliserOutput out = s.update(in);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f, out.pitchSetpointDeg);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -30.0f, out.rollSetpointDeg);
    TEST_ASSERT_EQUAL_INT16(0, out.elevator);
    TEST_ASSERT_EQUAL_INT16(0, out.rudder);
}

static void test_pitch_offset_shifts_centre() {
    StabiliserConfig c = pOnlyConfig();
    c.pitchOffsetDeg = 2.0f;
    Stabiliser s(c);
    const StabiliserOutput out = s.update(level());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f, out.pitchSetpointDeg);
    TEST_ASSERT_EQUAL_INT16(40, out.elevator);
}

static void test_output_is_clamped_to_command_range() {
    StabiliserConfig c = pOnlyConfig();
    c.pitch.outputLimit = 5000.0f;  // even if the PID limit is set too high
    Stabiliser s(c);
    StabiliserInput in = level();
    in.pitchDeg = -90.0f;
    TEST_ASSERT_EQUAL_INT16(1000, s.update(in).elevator);
}

static void test_rate_damping_on_both_axes() {
    StabiliserConfig c = pOnlyConfig();
    c.pitch.kd = 4.0f;
    c.roll.kd = 3.0f;
    Stabiliser s(c);
    StabiliserInput in = level();
    in.pitchRateDps = 50.0f;  // nose going up fast
    in.rollRateDps = -20.0f;  // rolling left
    const StabiliserOutput out = s.update(in);
    TEST_ASSERT_EQUAL_INT16(-200, out.elevator);  // brakes the nose
    TEST_ASSERT_EQUAL_INT16(60, out.rudder);      // brakes the roll
}

static void test_integral_builds_up_and_reset_clears_it() {
    StabiliserConfig c;
    c.pitch.ki = 10.0f;
    c.pitch.integralLimit = 200.0f;
    c.pitch.outputLimit = 1000.0f;
    Stabiliser s(c);
    StabiliserInput in = level();
    in.pitchDeg = -2.0f;  // a small error that does not go away
    in.dtS = 0.1f;
    for (int i = 0; i < 10; ++i) {
        s.update(in);  // 1 s * 2 deg * 10 = 20
    }
    TEST_ASSERT_INT16_WITHIN(1, 20, s.update(level()).elevator);
    s.reset();
    TEST_ASSERT_EQUAL_INT16(0, s.update(level()).elevator);
}

static void test_zero_dt_keeps_last_output_and_long_dt_is_limited() {
    StabiliserConfig c = pOnlyConfig();
    c.pitch.ki = 10.0f;
    c.pitch.integralLimit = 1000.0f;
    Stabiliser s(c);
    StabiliserInput in = level();
    in.pitchDeg = -10.0f;
    const int16_t first = s.update(in).elevator;  // P 200 + I 0.5
    in.dtS = 0.0f;
    TEST_ASSERT_EQUAL_INT16(first, s.update(in).elevator);
    in.dtS = 5.0f;  // loop blocked 5 s: only 0.1 s counted -> I +10, not +500
    TEST_ASSERT_INT16_WITHIN(1, 211, s.update(in).elevator);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_pid_rate_damps_against_movement);
    RUN_TEST(test_pid_rate_no_kick_when_setpoint_jumps);
    RUN_TEST(test_pid_rate_ignores_zero_dt);
    RUN_TEST(test_active_only_when_requested_imu_ok_and_link_ok);
    RUN_TEST(test_level_plane_sticks_centred_gives_neutral);
    RUN_TEST(test_nose_down_gives_up_elevator);
    RUN_TEST(test_right_wing_down_gives_left_rudder);
    RUN_TEST(test_sticks_set_wanted_angles);
    RUN_TEST(test_pitch_offset_shifts_centre);
    RUN_TEST(test_output_is_clamped_to_command_range);
    RUN_TEST(test_rate_damping_on_both_axes);
    RUN_TEST(test_integral_builds_up_and_reset_clears_it);
    RUN_TEST(test_zero_dt_keeps_last_output_and_long_dt_is_limited);
    return UNITY_END();
}
