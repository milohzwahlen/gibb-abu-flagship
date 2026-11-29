#include "stabiliser.h"

#include <cmath>

namespace flagship::control {

namespace {

// Longest time step used in the calculation (seconds).
constexpr float kMaxDtS = 0.1f;

int16_t toCommand(float value) {
    const float limit = static_cast<float>(kCommandMax);
    if (value > limit) {
        value = limit;
    } else if (value < -limit) {
        value = -limit;
    }
    return static_cast<int16_t>(std::lround(value));
}

}  // namespace

bool stabilisationActive(bool requested, bool imuOk, bool failsafe) {
    return requested && imuOk && !failsafe;
}

StabiliserOutput Stabiliser::update(const StabiliserInput& in) {
    StabiliserOutput out;
    // Stick -> wanted angle: -1000 .. +1000 -> -max .. +max degrees.
    out.pitchSetpointDeg = config_.pitchOffsetDeg +
                           static_cast<float>(in.elevatorStick) / kCommandMax * config_.maxPitchDeg;
    out.rollSetpointDeg = static_cast<float>(in.rudderStick) / kCommandMax * config_.maxRollDeg;

    if (in.dtS <= 0.0f) {
        // No time has passed: keep the last surface positions.
        out.elevator = last_.elevator;
        out.rudder = last_.rudder;
        return out;
    }
    // A very long step (loop was blocked) would make the I part jump: limit it.
    const float dt = in.dtS < kMaxDtS ? in.dtS : kMaxDtS;
    // Nose too low (setpoint > pitch) -> positive error -> elevator up.
    const float elevator =
        pitchPid_.updateWithRate(out.pitchSetpointDeg - in.pitchDeg, in.pitchRateDps, dt);
    // Right wing too low (roll > setpoint) -> negative error -> rudder left -> rolls left.
    const float rudder =
        rollPid_.updateWithRate(out.rollSetpointDeg - in.rollDeg, in.rollRateDps, dt);
    out.elevator = toCommand(elevator);
    out.rudder = toCommand(rudder);
    last_ = out;
    return out;
}

void Stabiliser::reset() {
    pitchPid_.reset();
    rollPid_.reset();
    last_ = StabiliserOutput{};
}

}  // namespace flagship::control
