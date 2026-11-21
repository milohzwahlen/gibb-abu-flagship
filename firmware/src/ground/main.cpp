// Ground station firmware - STAGE 0: bring-up.
//
// This first version does not send anything yet. It checks that the joysticks are
// wired correctly:
//   1. at start-up it measures the rest position (centre) of every axis
//      -> do NOT touch the sticks during the first second
//   2. then it prints raw values (0..4095) and the mapped commands (-1000..+1000)
//      plus the button states 10 times per second
//
// Expected: sticks at rest -> commands 0; full deflection -> about +/-1000;
// buttons show "pressed" only while pressed.
//
// Bench test: docs/bench-tests.md, test G1.

#include <Arduino.h>

#include "config.h"
#include "control.h"

namespace {

using namespace flagship::ground;
using flagship::control::AxisCalibration;
using flagship::control::axisToCommand;

struct Axis {
    const char* name;
    uint8_t pin;
    AxisCalibration calibration;
};

Axis axes[] = {
    {"rudder", kPinStickRudder, {}},
    {"elevator", kPinStickElevator, {}},
    {"throttle", kPinStickThrottle, {}},
    {"aux", kPinStickAux, {}},
};

// Averages several readings: single ADC readings on the ESP32 are a bit noisy.
uint16_t readAveraged(uint8_t pin) {
    constexpr int kSamples = 8;
    uint32_t sum = 0;
    for (int i = 0; i < kSamples; ++i) {
        sum += analogRead(pin);
    }
    return static_cast<uint16_t>(sum / kSamples);
}

void calibrateCenters() {
    Serial.println("Calibrating stick centres - do not touch the sticks...");
    for (auto& axis : axes) {
        uint32_t sum = 0;
        constexpr int kReadings = 50;
        for (int i = 0; i < kReadings; ++i) {
            sum += readAveraged(axis.pin);
            delay(10);
        }
        axis.calibration.center = static_cast<uint16_t>(sum / kReadings);
        Serial.printf("  %-8s centre = %u\n", axis.name, axis.calibration.center);
    }
}

bool isPressed(uint8_t pin) {
    return digitalRead(pin) == LOW;
}

}  // namespace

void setup() {
    Serial.begin(kSerialBaud);
    const uint32_t start = millis();
    while (!Serial && millis() - start < 3000) {
        delay(10);
    }

    pinMode(kPinButtonStab, INPUT_PULLUP);
    pinMode(kPinButtonArm, INPUT_PULLUP);
    analogReadResolution(12);  // 0..4095

    Serial.println();
    Serial.println("=== Flagship ground station - stage 0 (bring-up) ===");
    calibrateCenters();
}

void loop() {
    for (const auto& axis : axes) {
        const uint16_t raw = readAveraged(axis.pin);
        Serial.printf("%s %4u -> %5d | ", axis.name, raw, axisToCommand(raw, axis.calibration));
    }
    Serial.printf("stab %s | arm %s\n", isPressed(kPinButtonStab) ? "PRESSED" : "-",
                  isPressed(kPinButtonArm) ? "PRESSED" : "-");
    delay(100);
}
