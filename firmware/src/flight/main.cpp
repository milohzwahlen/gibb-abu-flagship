// Flagship flight firmware - STAGE 0: bring-up.
//
// This first version does not fly anything yet. It checks that the board and the
// sensors work:
//   1. prints a banner on the serial monitor (proves upload + USB work)
//   2. blinks the built-in LED (proves the program is running)
//   3. scans the I2C bus every 2 seconds and lists the sensors it finds
//
// Expected serial output with all three Qwiic sensors connected:
//   0x42  GPS (SAM-M8Q)        found
//   0x47  Barometer (BMP581)   found
//   0x6B  IMU (LSM6DSV16X)     found
//
// Bench test: docs/bench-tests.md, test F1.

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

namespace {

using namespace flagship::flight;

struct KnownDevice {
    uint8_t address;
    const char* name;
};

constexpr KnownDevice kExpectedDevices[] = {
    {kI2cAddressGps, "GPS (SAM-M8Q)"},
    {kI2cAddressBaro, "Barometer (BMP581)"},
    {kI2cAddressImu, "IMU (LSM6DSV16X)"},
};

// I2C: every sensor on the bus has its own address. To check if a sensor is there, we
// start a transmission to its address and see if anything answers (error code 0).
bool deviceAnswers(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void scanI2cBus() {
    Serial.println();
    Serial.println("I2C scan:");

    for (const auto& device : kExpectedDevices) {
        Serial.printf("  0x%02X  %-20s %s\n", device.address, device.name,
                      deviceAnswers(device.address) ? "found" : "MISSING");
    }

    // Also report anything unexpected (helps to find wiring mistakes).
    for (uint8_t address = 1; address < 127; ++address) {
        bool expected = false;
        for (const auto& device : kExpectedDevices) {
            expected = expected || device.address == address;
        }
        if (!expected && deviceAnswers(address)) {
            Serial.printf("  0x%02X  unknown device\n", address);
        }
    }
}

uint32_t lastScanMs = 0;
uint32_t lastBlinkMs = 0;
bool ledOn = false;

}  // namespace

void setup() {
    Serial.begin(kSerialBaud);
    // The Nano ESP32 talks to the PC over native USB. Wait up to 3 s so the first
    // lines are not lost while the PC opens the serial port.
    const uint32_t start = millis();
    while (!Serial && millis() - start < 3000) {
        delay(10);
    }

    pinMode(LED_BUILTIN, OUTPUT);
    Wire.begin();  // SDA = A4, SCL = A5

    Serial.println();
    Serial.println("=== Flagship flight firmware - stage 0 (bring-up) ===");
    Serial.printf("CPU %lu MHz, free heap %lu bytes, PSRAM %lu bytes\n",
                  static_cast<unsigned long>(getCpuFrequencyMhz()),
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getPsramSize()));
}

void loop() {
    const uint32_t now = millis();

    if (now - lastBlinkMs >= 500) {
        lastBlinkMs = now;
        ledOn = !ledOn;
        digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
    }

    if (now - lastScanMs >= 2000) {
        lastScanMs = now;
        scanI2cBus();
    }
}
