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

void Pid::reset() {
    integral_ = 0.0f;
    previousError_ = 0.0f;
    hasPrevious_ = false;
}

}  // namespace flagship::control
