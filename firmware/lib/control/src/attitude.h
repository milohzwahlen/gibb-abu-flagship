// Attitude estimation (stage 3): roll and pitch from gyroscope + accelerometer.
//
// Pure C++, no Arduino. Unit tested in test/test_sensors.
//
// Body frame used everywhere in the flight software (standard in aviation):
//   x = forward (nose), y = right (right wing), z = down
//   roll  > 0: right wing down        roll rate  p > 0: rolling to the right
//   pitch > 0: nose up                pitch rate q > 0: nose going up
//                                     yaw rate   r > 0: nose turning right

#pragma once

#include <cstdint>

namespace flagship::control {

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

// ---------------------------------------------------------------------------------
// Sensor axes -> body axes
// ---------------------------------------------------------------------------------
//
// The IMU chip has its own axes (printed on the SparkFun board). How they point in the
// plane depends on how the board is mounted. AxisMap says, for each body axis, which
// sensor axis it is: 1 = sensor X, 2 = sensor Y, 3 = sensor Z, negative = reversed.
// Example: board flat, chip up, sensor X to the nose -> forward = 1, right = -2,
// down = -3 (sensor Y points to the left wing, sensor Z points up).
struct AxisMap {
    int8_t forward = 1;
    int8_t right = -2;
    int8_t down = -3;
};

Vec3 sensorToBody(const Vec3& sensor, const AxisMap& map);

// ---------------------------------------------------------------------------------
// Complementary filter
// ---------------------------------------------------------------------------------
//
// Two sensors, two weaknesses:
//   - The gyroscope measures rotation speed. Adding it up over time ("integrating")
//     gives the angle, smooth and fast - but small errors add up, the angle slowly
//     "drifts" away.
//   - The accelerometer measures gravity, so it knows where "down" is - it never
//     drifts, but every bump and every acceleration (e.g. the hand launch) disturbs it.
// The complementary filter uses the gyroscope for fast changes and pulls the result
// slowly (time constant kAccelTimeConstantS) towards the accelerometer's angle. When
// the measured acceleration is far from 1 g, the accelerometer is not trusted at all.
//
// Known limit: in a long, steady turn the accelerometer "feels" no tilt (like a
// passenger in a banked curve), so the roll angle is slowly pulled towards 0. With a
// time constant of a few seconds this is acceptable for our short flights.
class AttitudeEstimator {
public:
    static constexpr float kAccelTimeConstantS = 2.0f;
    static constexpr float kAccelTrustMinG = 0.8f;  // accelerometer used only between
    static constexpr float kAccelTrustMaxG = 1.2f;  // these magnitudes

    // accelG: specific force in g (at rest, level: z = -1). gyroDps: degrees per second.
    // Both in body axes. dtS: seconds since the last update.
    void update(const Vec3& accelG, const Vec3& gyroDps, float dtS);

    float rollDeg() const { return rollDeg_; }
    float pitchDeg() const { return pitchDeg_; }
    bool initialised() const { return initialised_; }

    // Angles the accelerometer alone would give (for tests and the bench test).
    static float accelRollDeg(const Vec3& accelG);
    static float accelPitchDeg(const Vec3& accelG);

private:
    float rollDeg_ = 0.0f;
    float pitchDeg_ = 0.0f;
    bool initialised_ = false;
};

// ---------------------------------------------------------------------------------
// Gyroscope zero-point calibration
// ---------------------------------------------------------------------------------
//
// A gyroscope at rest does not show exactly 0 but a small offset ("bias"), different
// for every chip. We average the readings during the first second after power-up -
// the plane must not be moved then - and subtract that average from then on.
class GyroBias {
public:
    explicit GyroBias(uint16_t samplesNeeded = 200) : needed_(samplesNeeded) {}

    void addSample(const Vec3& gyroDps);
    bool done() const { return count_ >= needed_; }
    Vec3 bias() const;
    Vec3 correct(const Vec3& gyroDps) const;

private:
    uint16_t needed_;
    uint16_t count_ = 0;
    Vec3 sum_;
};

}  // namespace flagship::control
