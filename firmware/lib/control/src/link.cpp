#include "link.h"

#include <algorithm>

namespace flagship::control {

void LinkStats::onPacket(uint16_t sequence) {
    if (hasSequence_) {
        // Unsigned arithmetic handles the wrap-around 65535 -> 0.
        const uint16_t difference = static_cast<uint16_t>(sequence - lastSequence_);
        if (difference == 0) {
            return;  // same packet twice: ignore completely
        }
        const uint16_t lost = static_cast<uint16_t>(difference - 1);
        if (lost < kResyncGap) {
            current_.lost = static_cast<uint16_t>(current_.lost + lost);
        }
    }
    hasSequence_ = true;
    lastSequence_ = sequence;
    current_.received = static_cast<uint16_t>(current_.received + 1);
}

bool LinkStats::update(uint32_t nowMs) {
    if (static_cast<uint32_t>(nowMs - windowStartMs_) < 1000) {
        return false;
    }
    last_ = current_;
    current_ = LinkSecond{};
    windowStartMs_ = nowMs;
    return true;
}

void FlightControl::onCommand(int16_t elevator, int16_t rudder, uint16_t throttle,
                              bool armed, uint32_t nowMs) {
    // Never trust numbers from the radio blindly: clamp them to the valid range.
    elevator_ = std::clamp<int16_t>(elevator, -kCommandMax, kCommandMax);
    rudder_ = std::clamp<int16_t>(rudder, -kCommandMax, kCommandMax);
    throttle_ = std::min<uint16_t>(throttle, kCommandMax);

    if (!armed) {
        motorEnabled_ = false;
    } else if (throttle_ == 0) {
        motorEnabled_ = true;  // interlock released: armed with throttle at zero
    }
    watchdog_.onPacket(nowMs);
}

FlightOutputs FlightControl::outputs(uint32_t nowMs) const {
    FlightOutputs out;
    out.motorEnabled = motorEnabled_;
    if (watchdog_.isLost(nowMs)) {
        return out;  // failsafe: defaults are throttle 0, surfaces neutral
    }
    out.failsafe = false;
    out.elevator = elevator_;
    out.rudder = rudder_;
    out.throttle = motorEnabled_ ? throttle_ : 0;
    return out;
}

}  // namespace flagship::control
