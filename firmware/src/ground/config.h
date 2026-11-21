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

}  // namespace flagship::ground
