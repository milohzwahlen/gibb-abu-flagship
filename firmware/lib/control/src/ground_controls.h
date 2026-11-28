// Ground station input logic (stage 2): buttons and the arm / stabilisation switches.
//
// Pure C++, no Arduino. Unit tested in test/test_ground.

#pragma once

#include <cstdint>

#include "control.h"

namespace flagship::control {

// ---------------------------------------------------------------------------------
// Push button with debouncing
// ---------------------------------------------------------------------------------
//
// A mechanical button does not switch cleanly: for a few milliseconds the contact
// "bounces" and the pin reads pressed / released / pressed ... ("contact bounce").
// Without debouncing one press could toggle a switch several times. Here a change is
// only accepted if the last accepted change is at least kDebounceMs ago.
class Button {
public:
    static constexpr uint32_t kDebounceMs = 30;

    // pressedNow: raw reading. Returns true exactly once per press (the moment it is
    // pressed down).
    bool pressedEdge(bool pressedNow, uint32_t nowMs);

private:
    bool state_ = false;
    bool hasChanged_ = false;
    uint32_t lastChangeMs_ = 0;
};

// ---------------------------------------------------------------------------------
// Arm switch, stabilisation switch and throttle of the ground station
// ---------------------------------------------------------------------------------
//
//   - arm button (joystick 2): toggles armed / disarmed. Disarming is the motor kill.
//   - while disarmed the throttle is held at 0, so arming always starts at throttle 0.
//   - stabilisation button (joystick 1): toggles stabilisation on / off.
//   - throttle stick: incremental (see IncrementalThrottle), only while armed.
class GroundControls {
public:
    explicit GroundControls(uint32_t throttleFullScaleMs = 2000)
        : throttle_(throttleFullScaleMs) {}

    void update(bool stabPressed, bool armPressed, int16_t throttleStick, uint32_t nowMs);

    bool armed() const { return armed_; }
    bool stabilisation() const { return stabilisation_; }
    uint16_t throttle() const { return throttle_.value(); }

private:
    Button stabButton_;
    Button armButton_;
    IncrementalThrottle throttle_;
    bool armed_ = false;
    bool stabilisation_ = false;
    bool hasLastUpdate_ = false;
    uint32_t lastUpdateMs_ = 0;
};

}  // namespace flagship::control
