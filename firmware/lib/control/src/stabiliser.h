// Automatic stabilisation (stage 4): keeps the plane at the attitude the pilot asks for.
//
// Pure C++, no Arduino. Unit tested in test/test_stabiliser.
//
// Mode: "angle mode" (self-levelling). With stabilisation ON the sticks no longer move
// the surfaces directly, they set the wanted ATTITUDE:
//   elevator stick -> wanted pitch angle  (centre = level, full = +/- maxPitchDeg)
//   rudder stick   -> wanted roll angle   (centre = wings level, full = +/- maxRollDeg)
// Sticks released -> the plane levels itself. Two PID controllers (control.h) compute
// the surface deflections that bring the measured attitude to the wanted one.
//
// Why the RUDDER controls roll: the flagship has no ailerons (ADR-001). Rudder right
// -> the nose yaws right -> the left wing moves faster and gets more lift, and with the
// dihedral (V-shape of the wing) the plane rolls right. So rudder is our roll control,
// only slower than ailerons.
//
// Sign conventions (body frame, see attitude.h):
//   elevator command > 0 = nose up (trailing edge of the elevator goes up)
//   rudder command   > 0 = nose right (trailing edge of the rudder goes right)
//   pitch > 0 = nose up, roll > 0 = right wing down
// The servo direction is fixed separately with kReverseElevator / kReverseRudder, and
// the stick direction with kInvert*Stick on the ground station (bench test S2).

#pragma once

#include <cstdint>

#include "control.h"

namespace flagship::control {

struct StabiliserConfig {
    PidGains pitch;              // error in degrees -> elevator command
    PidGains roll;               // error in degrees -> rudder command
    float maxPitchDeg = 20.0f;   // full elevator stick = this pitch angle
    float maxRollDeg = 30.0f;    // full rudder stick = this bank angle
    float pitchOffsetDeg = 0.0f; // pitch with the stick centred (e.g. +2 = slight climb)
};

struct StabiliserInput {
    int16_t elevatorStick = 0;  // -1000 .. +1000 from the ground station
    int16_t rudderStick = 0;
    float rollDeg = 0.0f;
    float pitchDeg = 0.0f;
    float rollRateDps = 0.0f;   // p (gyro)
    float pitchRateDps = 0.0f;  // q (gyro)
    float dtS = 0.0f;           // time since the last call
};

struct StabiliserOutput {
    int16_t elevator = 0;  // -1000 .. +1000
    int16_t rudder = 0;
    float pitchSetpointDeg = 0.0f;
    float rollSetpointDeg = 0.0f;
};

// The stabilisation only runs when it is wanted AND it is safe:
//   - the pilot switched it on (ground station, joystick 1 button)
//   - the IMU works (otherwise the attitude is unknown - steering by it would be blind)
//   - the link is OK (in failsafe the surfaces go neutral, ADR-011)
bool stabilisationActive(bool requested, bool imuOk, bool failsafe);

class Stabiliser {
public:
    explicit Stabiliser(const StabiliserConfig& config)
        : config_(config), pitchPid_(config.pitch), rollPid_(config.roll) {}

    StabiliserOutput update(const StabiliserInput& in);

    // Call while the stabilisation is off: forget the I part, so switching on again
    // starts fresh (no old correction kept from minutes ago).
    void reset();

private:
    StabiliserConfig config_;
    Pid pitchPid_;
    Pid rollPid_;
    StabiliserOutput last_;
};

}  // namespace flagship::control
