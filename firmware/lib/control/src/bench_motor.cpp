#include "bench_motor.h"

namespace flagship::control {

void BenchMotor::handleKey(char key, uint32_t nowMs) {
    if (key == '\r' || key == '\n') {
        return;
    }

    if (key == 'a') {
        // Arming always starts at zero throttle, never at an old value.
        armed_ = true;
        throttle_ = 0;
        hold_.onPacket(nowMs);
        return;
    }

    if (key >= '0' && key <= '3') {
        if (!armed_) {
            return;  // throttle keys do nothing until the motor is armed
        }
        throttle_ = static_cast<uint16_t>((key - '0') * 100);
        if (throttle_ > kMaxThrottle) {
            throttle_ = kMaxThrottle;
        }
        hold_.onPacket(nowMs);
        return;
    }

    // Every other key is a stop key.
    stop();
}

uint16_t BenchMotor::throttle(uint32_t nowMs) {
    if (armed_ && hold_.isLost(nowMs)) {
        stop();  // no command for too long -> same as a lost radio link
    }
    return armed_ ? throttle_ : 0;
}

}  // namespace flagship::control
