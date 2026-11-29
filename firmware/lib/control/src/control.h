// Pure control logic shared by both firmwares.
//
// Nothing in here touches hardware or includes Arduino headers. That makes it possible
// to unit test all of it on the PC (test/test_control). The firmware in src/ reads the
// hardware, calls these functions and writes the results back to the hardware.

#pragma once

#include <cstdint>

namespace flagship::control {

// Command range used everywhere in the project (see protocol.h):
//   surfaces: -1000 .. +1000, throttle: 0 .. 1000
constexpr int16_t kCommandMax = 1000;

// ---------------------------------------------------------------------------------
// Joystick -> command
// ---------------------------------------------------------------------------------
//
// The ESP32 reads an analog voltage as a number from 0 (0 V) to 4095 (3.3 V).
// A joystick at rest sits roughly in the middle, but never exactly at 2048, and the
// ends are not exactly 0 / 4095. So every axis is calibrated: we store where its centre,
// minimum and maximum are and map from there.
struct AxisCalibration {
    uint16_t minimum = 0;
    uint16_t center = 2048;
    uint16_t maximum = 4095;
    uint16_t deadband = 80;  // small movements around the centre are ignored (no jitter)
    bool inverted = false;   // flip direction if the stick is mounted the other way round
};

// Maps a raw ADC reading to -1000..+1000 using the calibration.
int16_t axisToCommand(uint16_t raw, const AxisCalibration& calibration);

// ---------------------------------------------------------------------------------
// Command -> servo / ESC pulse
// ---------------------------------------------------------------------------------
//
// Servos and ESCs are controlled with a pulse sent 50 times per second (every 20 ms).
// The pulse length encodes the position: 1000 us = one end, 1500 us = middle,
// 2000 us = other end. This is called PWM (pulse width modulation).
constexpr uint16_t kPulseMinUs = 1000;
constexpr uint16_t kPulseCenterUs = 1500;
constexpr uint16_t kPulseMaxUs = 2000;

// -1000..+1000 -> 1000..2000 us. Values outside the range are clamped.
uint16_t surfaceToPulseUs(int16_t command);

// 0..1000 -> 1000..2000 us. Values outside the range are clamped.
uint16_t throttleToPulseUs(uint16_t throttle);

// The ESP32 makes these pulses with a hardware timer (the "LEDC" peripheral). It does
// not take microseconds but a "duty" value: how many of its 2^resolutionBits counter
// steps per period the signal stays high. Example with 50 Hz (period 20000 us) and
// 14 bits (16384 steps): 1500 us -> 1500 / 20000 * 16384 = 1229 steps.
// Rounded to the nearest step. Pulses longer than the period give a full duty.
uint32_t pulseUsToDuty(uint16_t pulseUs, uint32_t periodUs, uint8_t resolutionBits);

// ---------------------------------------------------------------------------------
// Test pattern for the bench
// ---------------------------------------------------------------------------------
//
// Triangle wave between -1000 and +1000, used to sweep the servos slowly back and
// forth. Starts at 0, reaches +1000 after a quarter period, 0 after half, -1000 after
// three quarters and 0 again after a full period.
int16_t triangleWave(uint32_t elapsedMs, uint32_t periodMs);

// ---------------------------------------------------------------------------------
// Throttle from a self-centring stick
// ---------------------------------------------------------------------------------
//
// The joysticks spring back to the centre, so the throttle cannot follow the stick
// position directly. Instead the stick *changes* the throttle: push up -> throttle
// rises, pull down -> throttle falls, centre -> throttle stays where it is.
class IncrementalThrottle {
public:
    // fullScaleMs: time to go from 0 to full throttle with the stick fully pushed.
    explicit IncrementalThrottle(uint32_t fullScaleMs = 2000) : fullScaleMs_(fullScaleMs) {}

    // stickCommand: -1000..+1000 from axisToCommand(). dtMs: time since the last call.
    uint16_t update(int16_t stickCommand, uint32_t dtMs);

    void reset() { throttle_ = 0.0f; }  // used by the motor kill switch
    uint16_t value() const { return static_cast<uint16_t>(throttle_ + 0.5f); }

private:
    uint32_t fullScaleMs_;
    float throttle_ = 0.0f;
};

// ---------------------------------------------------------------------------------
// Link watchdog (failsafe)
// ---------------------------------------------------------------------------------
//
// The flagship must notice when the radio link is lost and then shut the motor off.
// Call onPacket() for every valid control packet; isLost() turns true when no packet
// arrived for `timeoutMs`.
class LinkWatchdog {
public:
    explicit LinkWatchdog(uint32_t timeoutMs) : timeoutMs_(timeoutMs) {}

    void onPacket(uint32_t nowMs) {
        lastPacketMs_ = nowMs;
        everReceived_ = true;
    }

    bool isLost(uint32_t nowMs) const {
        // Before the first packet the link counts as lost (motor stays off after boot).
        // The subtraction is overflow-safe: millis() wraps after ~49 days.
        return !everReceived_ || static_cast<uint32_t>(nowMs - lastPacketMs_) > timeoutMs_;
    }

private:
    uint32_t timeoutMs_;
    uint32_t lastPacketMs_ = 0;
    bool everReceived_ = false;
};

// ---------------------------------------------------------------------------------
// PID controller (for the automatic stabilisation)
// ---------------------------------------------------------------------------------
//
// A PID controller turns an error (e.g. "the plane is rolled 10 degrees right, it
// should be level") into a correction (e.g. "rudder 15 % left"):
//   P (proportional): the bigger the error, the bigger the correction
//   I (integral):     corrects small errors that last a long time (e.g. a crooked wing)
//   D (derivative):   dampens - reacts to how fast the error changes, avoids overshoot
struct PidGains {
    float kp = 0.0f;
    float ki = 0.0f;
    float kd = 0.0f;
    float integralLimit = 0.0f;  // anti wind-up: the I part never exceeds this
    float outputLimit = 0.0f;    // the total output is clamped to +/- this
};

class Pid {
public:
    explicit Pid(const PidGains& gains) : gains_(gains) {}

    // error = setpoint - measurement. dtSeconds: time since the last call (> 0).
    // D is computed from how fast the error changes.
    float update(float error, float dtSeconds);

    // Same, but D uses a measured rate (e.g. the gyroscope: degrees per second) instead
    // of differentiating the error. Better for the stabilisation: the gyro measures the
    // rotation directly (no noise from subtracting two angles), and moving the stick
    // (= changing the setpoint) gives no sudden jump ("derivative kick").
    // measuredRate > 0 means the measurement is increasing, so D works against it.
    float updateWithRate(float error, float measuredRate, float dtSeconds);

    void reset();

private:
    PidGains gains_;
    float integral_ = 0.0f;
    float previousError_ = 0.0f;
    bool hasPrevious_ = false;
};

}  // namespace flagship::control
