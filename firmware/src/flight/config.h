// Pin assignment and constants of the flight firmware.
// Wiring: see docs/wiring.md. Always use Arduino pin names (D2, A4 ...), never GPIO numbers.

#pragma once

#include <Arduino.h>

#include "attitude.h"
#include "stabiliser.h"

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

// How the IMU board sits in the plane (see lib/control/src/attitude.h, AxisMap).
// Default: board flat, chip up, sensor X arrow to the nose. Confirmed in bench test S1
// (29 Nov 2026): nose up -> pitch + and q +, right wing down -> roll + and p +.
constexpr control::AxisMap kImuAxes{/*forward=*/1, /*right=*/-2, /*down=*/-3};

// Mounting error of the IMU: the angles shown with the plane standing level (bench test
// S1) are subtracted. Example: S1 shows pitch +3.5 with the plane level -> 3.5f.
// Measured in S1 on 29 Nov 2026 with the housing lying on the desk. Check again once the
// housing is built into the fuselage (the fuselage's level is what counts).
constexpr float kRollTrimDeg = 0.9f;
constexpr float kPitchTrimDeg = 0.6f;

// Stabilisation (stage 4, ADR-015). START VALUES - tuned in the flight tests.
// Units: elevator / rudder command (-1000 .. +1000) per degree of error (kp), per
// degree-second (ki) and per degree per second of rotation (kd).
// How to read them: pitch kp 20 -> nose 10 deg too low gives elevator 200 (20 % of
// the full deflection). kd 4 -> nose turning up at 50 deg/s gives -200 (brake).
// Tuning in the field: plane wobbles / oscillates -> lower kp (and kd a little);
// reacts too lazily -> raise kp. Change one value at a time, by about 30 %.
constexpr control::PidGains kPitchGains{/*kp=*/20.0f, /*ki=*/5.0f, /*kd=*/4.0f,
                                        /*integralLimit=*/200.0f, /*outputLimit=*/700.0f};
// Roll with the rudder works slower than with ailerons (via yaw + dihedral), so more
// kp and less I (an I part on roll can make the plane fly in slow circles).
constexpr control::PidGains kRollGains{/*kp=*/25.0f, /*ki=*/2.0f, /*kd=*/3.0f,
                                       /*integralLimit=*/150.0f, /*outputLimit=*/800.0f};
constexpr control::StabiliserConfig kStabiliserConfig{
    kPitchGains, kRollGains, /*maxPitchDeg=*/20.0f, /*maxRollDeg=*/30.0f,
    /*pitchOffsetDeg=*/0.0f};

// Failsafe: motor off if no valid control packet arrived for this long.
constexpr uint32_t kLinkTimeoutMs = 500;

constexpr uint32_t kSerialBaud = 115200;

// Servo directions. A servo can be mounted either way round; if a control surface moves
// the wrong way, set its value to true (checked when the servos are built into the plane).
// Both true since the build-in check (1 Dec 2026, seen from the front): stick towards
// the pilot moved the elevator trailing edge DOWN, stick right moved the rudder trailing
// edge to the plane's LEFT. Reversing here flips manual and stabilised control together.
constexpr bool kReverseElevator = true;
constexpr bool kReverseRudder = true;

}  // namespace flagship::flight
