#include "attitude.h"

#include <algorithm>
#include <cmath>

namespace flagship::control {

namespace {

constexpr float kRadToDeg = 57.2957795f;
constexpr float kDegToRad = 1.0f / kRadToDeg;

float pick(const Vec3& v, int8_t axis) {
    const float value = std::abs(axis) == 1 ? v.x : (std::abs(axis) == 2 ? v.y : v.z);
    return axis < 0 ? -value : value;
}

}  // namespace

Vec3 sensorToBody(const Vec3& sensor, const AxisMap& map) {
    return Vec3{pick(sensor, map.forward), pick(sensor, map.right), pick(sensor, map.down)};
}

float AttitudeEstimator::accelRollDeg(const Vec3& a) {
    // At rest the accelerometer measures the reaction to gravity: level -> z = -1 g.
    // Right wing down -> the measured force tilts towards -y.
    return std::atan2(-a.y, -a.z) * kRadToDeg;
}

float AttitudeEstimator::accelPitchDeg(const Vec3& a) {
    // Nose up -> part of the force points along +x.
    return std::atan2(a.x, std::sqrt(a.y * a.y + a.z * a.z)) * kRadToDeg;
}

void AttitudeEstimator::update(const Vec3& accelG, const Vec3& gyroDps, float dtS) {
    const float magnitude =
        std::sqrt(accelG.x * accelG.x + accelG.y * accelG.y + accelG.z * accelG.z);
    const bool accelTrusted = magnitude > kAccelTrustMinG && magnitude < kAccelTrustMaxG;

    if (!initialised_) {
        if (!accelTrusted) {
            return;  // wait for a calm moment to get a good starting attitude
        }
        rollDeg_ = accelRollDeg(accelG);
        pitchDeg_ = accelPitchDeg(accelG);
        initialised_ = true;
        return;
    }
    if (dtS <= 0.0f || dtS > 0.5f) {
        return;  // invalid or huge time step (e.g. after a pause): skip it
    }

    // 1. Gyroscope: body rates p, q, r -> change of roll and pitch ("Euler angle rates").
    //    For a level plane this is simply roll += p*dt and pitch += q*dt; the extra terms
    //    are needed when the plane is already rolled or pitched.
    const float roll = rollDeg_ * kDegToRad;
    const float pitch = std::clamp(pitchDeg_, -85.0f, 85.0f) * kDegToRad;  // tan(90°) = ∞
    const float p = gyroDps.x;
    const float q = gyroDps.y;
    const float r = gyroDps.z;
    const float rollRate = p + (q * std::sin(roll) + r * std::cos(roll)) * std::tan(pitch);
    const float pitchRate = q * std::cos(roll) - r * std::sin(roll);
    rollDeg_ += rollRate * dtS;
    pitchDeg_ += pitchRate * dtS;

    // Keep roll in -180 .. +180 degrees.
    if (rollDeg_ > 180.0f) rollDeg_ -= 360.0f;
    if (rollDeg_ < -180.0f) rollDeg_ += 360.0f;

    // 2. Accelerometer: pull slowly towards its angle (only if it can be trusted).
    if (accelTrusted) {
        const float weight = dtS / (kAccelTimeConstantS + dtS);
        float rollError = accelRollDeg(accelG) - rollDeg_;
        if (rollError > 180.0f) rollError -= 360.0f;  // take the short way round
        if (rollError < -180.0f) rollError += 360.0f;
        rollDeg_ += weight * rollError;
        pitchDeg_ += weight * (accelPitchDeg(accelG) - pitchDeg_);
    }
}

void GyroBias::addSample(const Vec3& gyroDps) {
    if (done()) {
        return;
    }
    sum_.x += gyroDps.x;
    sum_.y += gyroDps.y;
    sum_.z += gyroDps.z;
    ++count_;
}

Vec3 GyroBias::bias() const {
    if (count_ == 0) {
        return Vec3{};
    }
    const float n = static_cast<float>(count_);
    return Vec3{sum_.x / n, sum_.y / n, sum_.z / n};
}

Vec3 GyroBias::correct(const Vec3& gyroDps) const {
    const Vec3 b = bias();
    return Vec3{gyroDps.x - b.x, gyroDps.y - b.y, gyroDps.z - b.z};
}

}  // namespace flagship::control
