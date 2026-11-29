#include "control.h"

#include <algorithm>

namespace flagship::control {

namespace {

template <typename T>
T clampValue(T value, T low, T high) {
    return std::min(std::max(value, low), high);
}

}  // namespace

int16_t axisToCommand(uint16_t raw, const AxisCalibration& c) {
    const int32_t value = raw;
    const int32_t center = c.center;
    int32_t command = 0;

    if (value > center + c.deadband) {
        // Upper half: (center + deadband) .. maximum  ->  0 .. +1000
        const int32_t span = static_cast<int32_t>(c.maximum) - center - c.deadband;
        command = span > 0 ? (value - center - c.deadband) * kCommandMax / span : 0;
    } else if (value < center - c.deadband) {
        // Lower half: minimum .. (center - deadband)  ->  -1000 .. 0
        const int32_t span = center - c.deadband - static_cast<int32_t>(c.minimum);
        command = span > 0 ? (value - center + c.deadband) * kCommandMax / span : 0;
    }

    command = clampValue<int32_t>(command, -kCommandMax, kCommandMax);
    if (c.inverted) {
        command = -command;
    }
    return static_cast<int16_t>(command);
}

uint16_t surfaceToPulseUs(int16_t command) {
    const int32_t clamped = clampValue<int32_t>(command, -kCommandMax, kCommandMax);
    const int32_t halfRange = (kPulseMaxUs - kPulseMinUs) / 2;  // 500 us
    return static_cast<uint16_t>(kPulseCenterUs + clamped * halfRange / kCommandMax);
}

uint16_t throttleToPulseUs(uint16_t throttle) {
    const int32_t clamped = clampValue<int32_t>(throttle, 0, kCommandMax);
    return static_cast<uint16_t>(kPulseMinUs + clamped * (kPulseMaxUs - kPulseMinUs) / kCommandMax);
}

uint32_t pulseUsToDuty(uint16_t pulseUs, uint32_t periodUs, uint8_t resolutionBits) {
    if (periodUs == 0 || resolutionBits > 20) {
        return 0;
    }
    const uint64_t steps = uint64_t{1} << resolutionBits;
    const uint64_t pulse = std::min<uint64_t>(pulseUs, periodUs);
    // + periodUs / 2 makes the integer division round to the nearest step.
    return static_cast<uint32_t>((pulse * steps + periodUs / 2) / periodUs);
}

int16_t triangleWave(uint32_t elapsedMs, uint32_t periodMs) {
    if (periodMs < 4) {
        return 0;
    }
    const int64_t quarter = periodMs / 4;
    const int64_t t = elapsedMs % periodMs;
    int64_t value = 0;
    if (t < quarter) {
        value = t * kCommandMax / quarter;  // 0 -> +1000
    } else if (t < 3 * quarter) {
        value = kCommandMax - (t - quarter) * kCommandMax / quarter;  // +1000 -> -1000
    } else {
        value = -kCommandMax + (t - 3 * quarter) * kCommandMax / quarter;  // -1000 -> 0
    }
    return static_cast<int16_t>(clampValue<int64_t>(value, -kCommandMax, kCommandMax));
}

uint16_t IncrementalThrottle::update(int16_t stickCommand, uint32_t dtMs) {
    if (fullScaleMs_ == 0) {
        return value();
    }
    // Full stick for fullScaleMs_ moves the throttle by the whole range (1000).
    const float change = static_cast<float>(stickCommand) * static_cast<float>(dtMs) /
                         static_cast<float>(fullScaleMs_);
    throttle_ = clampValue(throttle_ + change, 0.0f, static_cast<float>(kCommandMax));
    return value();
}

float Pid::update(float error, float dtSeconds) {
    if (dtSeconds <= 0.0f) {
        return 0.0f;
    }

    integral_ += error * dtSeconds * gains_.ki;
    integral_ = clampValue(integral_, -gains_.integralLimit, gains_.integralLimit);

    // No derivative on the very first call: there is no previous error yet.
    const float derivative = hasPrevious_ ? (error - previousError_) / dtSeconds : 0.0f;
    previousError_ = error;
    hasPrevious_ = true;

    const float output = gains_.kp * error + integral_ + gains_.kd * derivative;
    return clampValue(output, -gains_.outputLimit, gains_.outputLimit);
}

float Pid::updateWithRate(float error, float measuredRate, float dtSeconds) {
    if (dtSeconds <= 0.0f) {
        return 0.0f;
    }
    integral_ += error * dtSeconds * gains_.ki;
    integral_ = clampValue(integral_, -gains_.integralLimit, gains_.integralLimit);
    // error = setpoint - measurement, so with a constant setpoint the error changes
    // with -measuredRate. That is why D has a minus here.
    const float output = gains_.kp * error + integral_ - gains_.kd * measuredRate;
    return clampValue(output, -gains_.outputLimit, gains_.outputLimit);
}

void Pid::reset() {
    integral_ = 0.0f;
    previousError_ = 0.0f;
    hasPrevious_ = false;
}

}  // namespace flagship::control
