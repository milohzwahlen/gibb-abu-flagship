// Flagship flight firmware - STAGE 1: servo and ESC outputs (bench test pattern).
//
// No radio yet. This version checks that the outputs and the power supply work:
//   - elevator (D3) and rudder (D4) servos sweep slowly back and forth
//     (rudder in the opposite direction, so you can tell them apart)
//   - the ESC (D2) gets "zero throttle" from the first moment on, so it can arm
//   - the motor runs only when commanded from the serial monitor (keys, see below)
//   - every start is counted in flash memory together with the reason for the start,
//     so we can find out if the Nano restarted because the voltage dropped ("brownout")
//
// Keys in the serial monitor (`pio device monitor`, no Enter needed):
//   a         arm the motor (throttle stays 0)
//   0 1 2 3   throttle 0 / 10 / 20 / 30 %  (only when armed; repeat within 15 s)
//   space     STOP motor (every key that is not listed above stops the motor too)
//   c         surfaces centre (sweep off)          (also stops the motor)
//   s         sweep on                              (also stops the motor)
//   r         reset the start/brownout counters     (also stops the motor)
//
// Built-in LED: fast blink = just (re)started, slow blink = running, on = motor armed.
//
// PROPELLER OFF. Bench tests: docs/bench-tests.md, tests F2 and F3.

#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <esp_system.h>

#include "bench_motor.h"
#include "config.h"
#include "control.h"
#include "pwm_output.h"

namespace {

using namespace flagship::flight;
using flagship::control::BenchMotor;
using flagship::control::kCommandMax;
using flagship::control::kPulseCenterUs;
using flagship::control::kPulseMinUs;
using flagship::control::surfaceToPulseUs;
using flagship::control::throttleToPulseUs;
using flagship::control::triangleWave;

PwmOutput esc(kPinEsc, kPwmChannelEsc);
PwmOutput elevator(kPinElevator, kPwmChannelElevator);
PwmOutput rudder(kPinRudder, kPwmChannelRudder);

BenchMotor motor(kBenchThrottleHoldMs);

bool sweepOn = true;
uint32_t sweepStartMs = 0;
uint32_t lastStatusMs = 0;
int16_t surfaceCommand = 0;

// --- start counter -------------------------------------------------------------------
//
// "Preferences" stores small values in the flash memory (NVS = non-volatile storage).
// They survive a restart and power loss, so after a test without USB we can still read
// how often the Nano started and why.

Preferences prefs;
uint32_t bootCount = 0;
uint32_t brownoutCount = 0;
const char* resetReasonText = "";

const char* describeResetReason(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_BROWNOUT: return "BROWNOUT (voltage too low!)";
        case ESP_RST_SW: return "software restart / upload";
        case ESP_RST_PANIC: return "CRASH (panic)";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT: return "WATCHDOG (program hung)";
        case ESP_RST_EXT: return "reset pin";
        case ESP_RST_DEEPSLEEP: return "wake from deep sleep";
        default: return "other";
    }
}

void countThisStart() {
    const esp_reset_reason_t reason = esp_reset_reason();
    resetReasonText = describeResetReason(reason);
    prefs.begin("stage1", false);
    bootCount = prefs.getUInt("boots", 0) + 1;
    brownoutCount = prefs.getUInt("brownouts", 0) + (reason == ESP_RST_BROWNOUT ? 1 : 0);
    prefs.putUInt("boots", bootCount);
    prefs.putUInt("brownouts", brownoutCount);
}

void resetCounters() {
    bootCount = 0;
    brownoutCount = 0;
    prefs.putUInt("boots", 0);
    prefs.putUInt("brownouts", 0);
}

// --- serial output --------------------------------------------------------------------

void printHelp() {
    Serial.println("Keys: a=arm  0/1/2/3=throttle 0/10/20/30%  space=STOP");
    Serial.println("      c=centre  s=sweep  r=reset counters  (c/s/r also stop the motor)");
}

void printI2cCheck() {
    // Same check as stage 0 (bench test F1), once at start-up.
    const uint8_t addresses[] = {kI2cAddressGps, kI2cAddressBaro, kI2cAddressImu};
    Serial.print("I2C:");
    for (uint8_t address : addresses) {
        Wire.beginTransmission(address);
        Serial.printf(" 0x%02X %s", address, Wire.endTransmission() == 0 ? "ok" : "MISSING");
    }
    Serial.println();
}

void printStatus(uint32_t now, uint16_t throttle) {
    Serial.printf("start #%lu (brownouts %lu) | up %5lu s | elev %+5d %4u us | "
                  "rud %+5d %4u us | motor %s %3u%% %4u us\n",
                  static_cast<unsigned long>(bootCount),
                  static_cast<unsigned long>(brownoutCount),
                  static_cast<unsigned long>(now / 1000), surfaceCommand,
                  elevator.pulseUs(), -surfaceCommand, rudder.pulseUs(),
                  motor.armed() ? "ARMED" : "off  ", throttle / 10, esc.pulseUs());
}

// --- inputs ----------------------------------------------------------------------------

void handleKeys(uint32_t now) {
    while (Serial.available() > 0) {
        const char key = static_cast<char>(Serial.read());
        const bool wasArmed = motor.armed();
        motor.handleKey(key, now);  // safety rules live in lib/control/bench_motor

        switch (key) {
            case 'c':
                sweepOn = false;
                Serial.println("> surfaces centre");
                break;
            case 's':
                sweepOn = true;
                sweepStartMs = now;
                Serial.println("> sweep on");
                break;
            case 'r':
                resetCounters();
                Serial.println("> counters reset");
                break;
            case 'a':
                Serial.println("> motor ARMED (throttle 0) - keys 1/2/3 to run, space to stop");
                break;
            case 'h':
            case '?':
                printHelp();
                break;
            default:
                break;
        }
        if (wasArmed && !motor.armed()) {
            Serial.println("> motor STOPPED");
        }
    }
}

// --- LED -------------------------------------------------------------------------------

void updateLed(uint32_t now) {
    bool on;
    if (motor.armed()) {
        on = true;  // steady: motor may run
    } else if (now < kBootCentreMs) {
        on = (now / 100) % 2 == 0;  // fast blink: just (re)started
    } else {
        on = (now / 500) % 2 == 0;  // slow blink: running normally
    }
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
}

}  // namespace

void setup() {
    // Outputs FIRST, before anything slow: the ESC must see "zero throttle" as early as
    // possible, and the servos should go to the centre instead of twitching.
    esc.begin(kPulseMinUs);
    elevator.begin(kPulseCenterUs);
    rudder.begin(kPulseCenterUs);

    pinMode(LED_BUILTIN, OUTPUT);
    countThisStart();

    Serial.begin(kSerialBaud);
    // Wait up to 2 s for the serial monitor; without USB we simply continue.
    const uint32_t start = millis();
    while (!Serial && millis() - start < 2000) {
        delay(10);
    }

    Wire.begin();  // SDA = A4, SCL = A5

    Serial.println();
    Serial.println("=== Flagship flight firmware - stage 1 (servo + ESC outputs) ===");
    Serial.printf("Start #%lu, reason: %s, brownouts so far: %lu\n",
                  static_cast<unsigned long>(bootCount), resetReasonText,
                  static_cast<unsigned long>(brownoutCount));
    printI2cCheck();
    printHelp();
    Serial.println("PROPELLER OFF!");

    sweepStartMs = kBootCentreMs;
}

void loop() {
    const uint32_t now = millis();

    handleKeys(now);

    // Surfaces: centred for the first seconds after a start, then sweep (if on).
    if (sweepOn && now >= kBootCentreMs) {
        surfaceCommand = triangleWave(now - sweepStartMs, kSweepPeriodMs);
    } else {
        surfaceCommand = 0;
    }
    elevator.writeMicroseconds(surfaceToPulseUs(surfaceCommand));
    rudder.writeMicroseconds(surfaceToPulseUs(static_cast<int16_t>(-surfaceCommand)));

    // Motor: BenchMotor returns 0 unless armed and recently commanded.
    const uint16_t throttle = motor.throttle(now);
    esc.writeMicroseconds(throttleToPulseUs(throttle));

    updateLed(now);

    // Status twice per second, only when a serial monitor is connected.
    if (Serial && now - lastStatusMs >= 500) {
        lastStatusMs = now;
        printStatus(now, throttle);
    }

    delay(5);  // the outputs only change every 20 ms anyway
}
