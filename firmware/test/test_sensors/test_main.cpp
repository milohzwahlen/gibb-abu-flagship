// Unit tests for attitude estimation, altitude and GPS distance
// (lib/control/src/attitude.h, navigation.h). Run on the PC: `pio test -e native`.

#include <unity.h>

#include <cmath>

#include "attitude.h"
#include "navigation.h"

using namespace flagship::control;

void setUp() {}
void tearDown() {}

static constexpr float kDegToRad = 3.14159265f / 180.0f;

// Accelerometer reading (body axes, g) of a plane at rest with the given attitude.
static Vec3 restingAccel(float rollDeg, float pitchDeg) {
    const float r = rollDeg * kDegToRad;
    const float p = pitchDeg * kDegToRad;
    return Vec3{std::sin(p), -std::sin(r) * std::cos(p), -std::cos(r) * std::cos(p)};
}

// ---------------------------------------------------------------- AxisMap

static void test_axis_map_default_board_flat_chip_up() {
    // Sensor: X to the nose, Y to the left wing, Z up.
    const Vec3 sensor{1.0f, 2.0f, 3.0f};
    const Vec3 body = sensorToBody(sensor, AxisMap{});
    TEST_ASSERT_EQUAL_FLOAT(1.0f, body.x);
    TEST_ASSERT_EQUAL_FLOAT(-2.0f, body.y);
    TEST_ASSERT_EQUAL_FLOAT(-3.0f, body.z);
}

static void test_axis_map_swapped_axes() {
    AxisMap map;
    map.forward = 2;   // sensor Y to the nose
    map.right = 1;     // sensor X to the right wing
    map.down = -3;
    const Vec3 body = sensorToBody(Vec3{1.0f, 2.0f, 3.0f}, map);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, body.x);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, body.y);
    TEST_ASSERT_EQUAL_FLOAT(-3.0f, body.z);
}

// ---------------------------------------------------------------- accelerometer angles

static void test_accel_angles_level() {
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, AttitudeEstimator::accelRollDeg(restingAccel(0, 0)));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, AttitudeEstimator::accelPitchDeg(restingAccel(0, 0)));
}

static void test_accel_angles_signs() {
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 30.0f, AttitudeEstimator::accelRollDeg(restingAccel(30, 0)));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -20.0f, AttitudeEstimator::accelRollDeg(restingAccel(-20, 0)));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 15.0f, AttitudeEstimator::accelPitchDeg(restingAccel(0, 15)));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -10.0f, AttitudeEstimator::accelPitchDeg(restingAccel(0, -10)));
}

// ---------------------------------------------------------------- AttitudeEstimator

static void test_estimator_starts_from_accelerometer() {
    AttitudeEstimator est;
    TEST_ASSERT_FALSE(est.initialised());
    est.update(restingAccel(10, 5), Vec3{}, 0.005f);
    TEST_ASSERT_TRUE(est.initialised());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, est.rollDeg());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 5.0f, est.pitchDeg());
}

static void test_estimator_waits_for_calm_start() {
    AttitudeEstimator est;
    est.update(Vec3{0.0f, 0.0f, -3.0f}, Vec3{}, 0.005f);  // 3 g: hand launch, not calm
    TEST_ASSERT_FALSE(est.initialised());
}

static void test_estimator_integrates_gyro() {
    AttitudeEstimator est;
    est.update(restingAccel(0, 0), Vec3{}, 0.005f);
    // Roll right at 90 deg/s for 0.5 s, accelerometer "disturbed" (not trusted).
    const Vec3 disturbed{0.0f, 0.0f, -2.0f};
    for (int i = 0; i < 100; ++i) {
        est.update(disturbed, Vec3{90.0f, 0.0f, 0.0f}, 0.005f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 45.0f, est.rollDeg());
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.0f, est.pitchDeg());
}

static void test_estimator_pulls_towards_accelerometer() {
    AttitudeEstimator est;
    est.update(restingAccel(0, 0), Vec3{}, 0.005f);
    // The plane is really at 20 deg pitch, gyro shows no rotation (e.g. drift was
    // corrected). After 5 time constants the estimate must be close to 20.
    for (int i = 0; i < 2000; ++i) {  // 10 s
        est.update(restingAccel(0, 20), Vec3{}, 0.005f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 20.0f, est.pitchDeg());
}

static void test_estimator_ignores_bad_time_step() {
    AttitudeEstimator est;
    est.update(restingAccel(0, 0), Vec3{}, 0.005f);
    est.update(restingAccel(0, 0), Vec3{1000.0f, 0.0f, 0.0f}, 2.0f);  // 2 s pause
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, est.rollDeg());
}

static void test_estimator_roll_wraps_around() {
    AttitudeEstimator est;
    est.update(restingAccel(170, 0), Vec3{}, 0.005f);
    const Vec3 disturbed{0.0f, 0.0f, -2.0f};
    for (int i = 0; i < 100; ++i) {
        est.update(disturbed, Vec3{40.0f, 0.0f, 0.0f}, 0.005f);  // +20 deg
    }
    TEST_ASSERT_FLOAT_WITHIN(0.5f, -170.0f, est.rollDeg());
}

// ---------------------------------------------------------------- GyroBias

static void test_gyro_bias_is_averaged_and_removed() {
    GyroBias bias(4);
    bias.addSample(Vec3{1.0f, -2.0f, 0.5f});
    bias.addSample(Vec3{3.0f, -2.0f, 0.5f});
    TEST_ASSERT_FALSE(bias.done());
    bias.addSample(Vec3{1.0f, -2.0f, 0.5f});
    bias.addSample(Vec3{3.0f, -2.0f, 0.5f});
    TEST_ASSERT_TRUE(bias.done());
    bias.addSample(Vec3{100.0f, 100.0f, 100.0f});  // ignored after done
    const Vec3 corrected = bias.correct(Vec3{12.0f, 0.0f, 0.5f});
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, corrected.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, corrected.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, corrected.z);
}

// ---------------------------------------------------------------- altitude

static void test_pressure_to_altitude() {
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, pressureToAltitudeM(101325.0f, 101325.0f));
    // Near sea level about 8.4 m per 100 Pa.
    TEST_ASSERT_FLOAT_WITHIN(0.2f, 8.4f, pressureToAltitudeM(101225.0f, 101325.0f));
    // Standard atmosphere: 89875 Pa is about 1000 m.
    TEST_ASSERT_FLOAT_WITHIN(5.0f, 1000.0f, pressureToAltitudeM(89875.0f, 101325.0f));
}

static void test_baro_reference_and_climb() {
    BaroAltitude baro;
    for (int i = 0; i < BaroAltitude::kReferenceSamples; ++i) {
        TEST_ASSERT_FALSE(baro.ready());
        baro.addPressure(96000.0f, 0.04f);
    }
    TEST_ASSERT_TRUE(baro.ready());
    // Climb: pressure 120 Pa lower, held for 3 s (10 time constants).
    for (int i = 0; i < 75; ++i) {
        baro.addPressure(95880.0f, 0.04f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.3f, 10.5f, baro.altitudeM());
}

static void test_baro_zero_sets_new_reference() {
    BaroAltitude baro;
    for (int i = 0; i < 100; ++i) {
        baro.addPressure(96000.0f - (i >= 25 ? 60.0f : 0.0f), 0.04f);
    }
    TEST_ASSERT_TRUE(baro.altitudeM() > 4.0f);
    baro.zero();
    baro.addPressure(95940.0f, 0.04f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 0.0f, baro.altitudeM());
}

static void test_baro_ignores_impossible_values() {
    BaroAltitude baro;
    baro.addPressure(0.0f, 0.04f);
    baro.addPressure(500000.0f, 0.04f);
    TEST_ASSERT_FALSE(baro.ready());
}

// ---------------------------------------------------------------- GPS distance

static void test_distance_north() {
    // 0.001 degree latitude = 111.2 m.
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 111.2f, distanceM(471700000, 75800000, 471710000, 75800000));
}

static void test_distance_east_shrinks_with_latitude() {
    // 0.001 degree longitude at 47.17 deg north = 111.2 m * cos(47.17) = 75.6 m.
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 75.6f, distanceM(471700000, 75800000, 471700000, 75810000));
}

static void test_distance_zero_and_small() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, distanceM(471700000, 75800000, 471700000, 75800000));
    // 1e-6 degree latitude = 11 cm.
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.11f, distanceM(471700000, 75800000, 471700010, 75800000));
}

static void test_home_set_on_first_fix_and_on_arming() {
    HomePosition home;
    home.update(false, 1, 1, false);
    TEST_ASSERT_FALSE(home.valid());
    home.update(true, 471700000, 75800000, false);
    TEST_ASSERT_TRUE(home.valid());
    home.update(true, 471710000, 75800000, false);  // moved, no arming: home stays
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 111.2f,
                             home.distanceFromHomeM(true, 471710000, 75800000));
    home.update(true, 471710000, 75800000, true);  // armed here: new home
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, home.distanceFromHomeM(true, 471710000, 75800000));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, home.distanceFromHomeM(false, 0, 0));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_axis_map_default_board_flat_chip_up);
    RUN_TEST(test_axis_map_swapped_axes);
    RUN_TEST(test_accel_angles_level);
    RUN_TEST(test_accel_angles_signs);
    RUN_TEST(test_estimator_starts_from_accelerometer);
    RUN_TEST(test_estimator_waits_for_calm_start);
    RUN_TEST(test_estimator_integrates_gyro);
    RUN_TEST(test_estimator_pulls_towards_accelerometer);
    RUN_TEST(test_estimator_ignores_bad_time_step);
    RUN_TEST(test_estimator_roll_wraps_around);
    RUN_TEST(test_gyro_bias_is_averaged_and_removed);
    RUN_TEST(test_pressure_to_altitude);
    RUN_TEST(test_baro_reference_and_climb);
    RUN_TEST(test_baro_zero_sets_new_reference);
    RUN_TEST(test_baro_ignores_impossible_values);
    RUN_TEST(test_distance_north);
    RUN_TEST(test_distance_east_shrinks_with_latitude);
    RUN_TEST(test_distance_zero_and_small);
    RUN_TEST(test_home_set_on_first_fix_and_on_arming);
    return UNITY_END();
}
