// Motor control for bench tests (stage 1), driven by keys typed in the serial monitor.
//
// In stage 1 there is no radio yet, so the motor is controlled from the laptop. This
// class contains only the safety rules, no hardware access, so they are unit tested
// (test/test_bench_motor):
//
//   'a'            arm: the motor may run from now on (throttle stays 0 until a number)
//   '0' .. '3'     throttle 0 %, 10 %, 20 %, 30 % - only when armed, otherwise ignored
//   any other key  STOP: throttle 0 and disarmed (space is the natural "panic" key)
//
// Like the radio failsafe later: a throttle command is only valid for `holdMs`. If no
// 'a' or number key arrives within that time (e.g. the USB cable was pulled), the motor
// stops and is disarmed. To keep it running, press the number key again.
//
// "Arming" here is our own software switch. The ESC has its own arming (it beeps when
// it has seen zero throttle after power-up); both are needed for the motor to turn.

#pragma once

#include <cstdint>

#include "control.h"

namespace flagship::control {

class BenchMotor {
public:
    // Highest throttle the keys can select (30 % of 1000). Propeller is off on the
    // bench anyway; the limit is a second line of defence.
    static constexpr uint16_t kMaxThrottle = 300;

    explicit BenchMotor(uint32_t holdMs) : hold_(holdMs) {}

    // Feed every key typed in the serial monitor. Line endings ('\r', '\n') are
    // ignored so that terminals which send them do not stop the motor.
    void handleKey(char key, uint32_t nowMs);

    // Current throttle 0..kMaxThrottle. Call regularly: this is where the hold timeout
    // is checked, which may disarm the motor.
    uint16_t throttle(uint32_t nowMs);

    bool armed() const { return armed_; }

    // Explicit stop, e.g. at start-up.
    void stop() {
        armed_ = false;
        throttle_ = 0;
    }

private:
    LinkWatchdog hold_;
    bool armed_ = false;
    uint16_t throttle_ = 0;
};

}  // namespace flagship::control
