// Pin assignment and constants of the flight firmware.
// Wiring: see docs/wiring.md. Always use Arduino pin names (D2, A4 ...), never GPIO numbers.

#pragma once

#include <Arduino.h>

namespace flagship::flight {

// Outputs (servo-style PWM signals, 3.3 V)
constexpr uint8_t kPinEsc = D2;       // motor speed controller (ESC)
constexpr uint8_t kPinElevator = D3;  // elevator servo
constexpr uint8_t kPinRudder = D4;    // rudder servo

// PWM signal for servos and ESC: 50 pulses per second (one every 20 ms).
// 14 bit is the highest resolution the ESP32-S3's LEDC supports; it gives steps of
// about 1.2 us, fine enough for servos (they ignore changes below ~5 us anyway).
constexpr uint32_t kPwmFrequencyHz = 50;
constexpr uint32_t kPwmPeriodUs = 1000000 / kPwmFrequencyHz;  // 20000 us
constexpr uint8_t kPwmResolutionBits = 14;
// Each output gets its own LEDC channel. Even numbers: on the ESP32 two neighbouring
// channels share a timer; using every second one keeps the outputs independent.
constexpr uint8_t kPwmChannelEsc = 0;
constexpr uint8_t kPwmChannelElevator = 2;
constexpr uint8_t kPwmChannelRudder = 4;

// I2C bus for the Qwiic sensors uses the board default: SDA = A4, SCL = A5.
constexpr uint8_t kI2cAddressGps = 0x42;   // SparkFun SAM-M8Q
constexpr uint8_t kI2cAddressBaro = 0x47;  // SparkFun BMP581
constexpr uint8_t kI2cAddressImu = 0x6B;   // SparkFun LSM6DSV16X

// Failsafe: motor off if no valid control packet arrived for this long.
constexpr uint32_t kLinkTimeoutMs = 500;

constexpr uint32_t kSerialBaud = 115200;

// Stage 1 bench test pattern
constexpr uint32_t kBootCentreMs = 3000;      // after a (re)start: surfaces centred this long
constexpr uint32_t kSweepPeriodMs = 4000;     // one full servo sweep -1000 .. +1000 .. -1000
constexpr uint32_t kBenchThrottleHoldMs = 15000;  // motor stops if no key for this long

}  // namespace flagship::flight
