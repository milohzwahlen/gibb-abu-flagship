// Pin assignment and constants of the ground station firmware.
// Wiring: see docs/wiring.md. Always use Arduino pin names (D2, A0 ...), never GPIO numbers.

#pragma once

#include <Arduino.h>

namespace flagship::ground {

// Analog inputs: only A0-A3 (ADC1). A6/A7 stop working while the radio is active.
constexpr uint8_t kPinStickRudder = A0;    // joystick 1 X
constexpr uint8_t kPinStickElevator = A1;  // joystick 1 Y
constexpr uint8_t kPinStickThrottle = A2;  // joystick 2 Y
constexpr uint8_t kPinStickAux = A3;       // joystick 2 X (reserved)

// Joystick buttons connect the pin to GND when pressed. With INPUT_PULLUP the pin
// reads HIGH when released and LOW when pressed.
constexpr uint8_t kPinButtonStab = D2;  // joystick 1 button: stabilisation on/off
constexpr uint8_t kPinButtonArm = D3;   // joystick 2 button: arm / motor kill

constexpr uint32_t kSerialBaud = 115200;

// Stick directions. If a stick works the wrong way round (e.g. throttle goes DOWN when
// you push the stick up), set its value to true. Checked in bench test L1.
// Convention (ADR-015): stick right = rudder command POSITIVE (nose right), stick towards
// the pilot = elevator command POSITIVE (nose up).
// Rudder true since S2 (29 Nov 2026): stick right moved the servo the same way as the
// stabilisation does for "right wing down" (which is a NEGATIVE command) -> the stick
// gave a negative command for "right".
constexpr bool kInvertRudderStick = true;
// Elevator true since the S2 repeat (29 Nov 2026): stick towards the pilot gave
// cmd_elev -1000 in the ground log.
constexpr bool kInvertElevatorStick = true;
constexpr bool kInvertThrottleStick = false;

// Time from 0 to full throttle with the throttle stick fully pushed (ADR-006).
constexpr uint32_t kThrottleFullScaleMs = 2000;

// The link counts as LOST on the ground when no telemetry arrived for this long.
constexpr uint32_t kTelemetryTimeoutMs = 1000;

}  // namespace flagship::ground
