// Flagship flight firmware - STAGE 3: radio link with failsafe + sensors.
//
// What it does:
//   - receives control packets from the ground station (ESP-NOW, 50 per second)
//   - drives ESC (D2), elevator (D3) and rudder (D4) from those commands
//   - FAILSAFE: no valid packet for kLinkTimeoutMs (500 ms) -> throttle 0, surfaces
//     neutral. Same state right after power-up.
//   - motor interlock: the motor only runs after the ground station was armed with the
//     throttle at 0 (rules in lib/control/src/link.h)
//   - sends telemetry back 10 times per second: signal strength (RSSI), lost control
//     packets per second, what the outputs really do, status flags
//   - reads the sensors (stage 3): attitude from the IMU, altitude from the barometer,
//     speed / position / distance from the GPS - all sent in the telemetry
//   - counts every start in flash (like stage 1) to detect brownouts
//
// Built-in LED: fast blink = FAILSAFE (no link), slow blink = link OK, on = motor enabled.
//
// After plugging in the battery: do NOT move the plane for 2 s (gyroscope calibration).
//
// PROPELLER OFF on the bench. Bench tests: docs/bench-tests.md, L1 and S1.

#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>

#include "../common/radio.h"
#include "config.h"
#include "control.h"
#include "link.h"
#include "protocol.h"
#include "pwm_output.h"
#include "sensors.h"

namespace {

using namespace flagship::flight;
using flagship::control::FlightControl;
using flagship::control::FlightOutputs;
using flagship::control::LinkSecond;
using flagship::control::LinkStats;
using flagship::control::kPulseCenterUs;
using flagship::control::kPulseMinUs;
using flagship::control::surfaceToPulseUs;
using flagship::control::throttleToPulseUs;
namespace protocol = flagship::protocol;
namespace radio = flagship::radio;

PwmOutput esc(kPinEsc, kPwmChannelEsc);
PwmOutput elevator(kPinElevator, kPwmChannelElevator);
PwmOutput rudder(kPinRudder, kPwmChannelRudder);

FlightControl flightControl(kLinkTimeoutMs);
Sensors sensors;

// --- data shared with the radio callback --------------------------------------------
//
// The receive callback runs in the Wi-Fi task, at the same time as loop(). A "critical
// section" (portENTER_CRITICAL / portEXIT_CRITICAL) makes sure only one of them uses
// these variables at a time, so loop() never sees a half-written packet.
portMUX_TYPE shared = portMUX_INITIALIZER_UNLOCKED;
protocol::ControlPacket pendingPacket{};
bool packetPending = false;
LinkStats controlStats;

void onRadioPacket(const uint8_t* data, int length) {
    protocol::ControlPacket packet;
    if (!protocol::decode(data, static_cast<size_t>(length), packet)) {
        return;  // not a valid control packet (e.g. our own telemetry, or noise)
    }
    portENTER_CRITICAL(&shared);
    pendingPacket = packet;
    packetPending = true;
    controlStats.onPacket(packet.header.sequence);
    portEXIT_CRITICAL(&shared);
}

// --- start counter (same as stage 1) ------------------------------------------------

Preferences prefs;
uint32_t bootCount = 0;
uint32_t brownoutCount = 0;

void countThisStart() {
    const bool brownout = esp_reset_reason() == ESP_RST_BROWNOUT;
    prefs.begin("stage1", false);  // same storage as stage 1, so the counters continue
    bootCount = prefs.getUInt("boots", 0) + 1;
    brownoutCount = prefs.getUInt("brownouts", 0) + (brownout ? 1 : 0);
    prefs.putUInt("boots", bootCount);
    prefs.putUInt("brownouts", brownoutCount);
}

// --- state for telemetry and serial output -------------------------------------------

uint16_t telemetrySequence = 0;
uint32_t lastTelemetryMs = 0;
uint32_t lastStatusMs = 0;
LinkSecond lastControlSecond;
bool lastArmed = false;
bool lastStab = false;

void sendTelemetry(uint32_t now, const FlightOutputs& out) {
    protocol::TelemetryPacket t{};
    t.uptimeMs = now;
    const SensorData& d = sensors.data();
    // Floats -> integers in the units of the packet (see protocol.h), with rounding.
    t.rollCentiDeg = static_cast<int16_t>(lroundf(d.rollDeg * 100.0f));
    t.pitchCentiDeg = static_cast<int16_t>(lroundf(d.pitchDeg * 100.0f));
    t.rollRateDeciDps = static_cast<int16_t>(lroundf(d.ratesDps.x * 10.0f));
    t.pitchRateDeciDps = static_cast<int16_t>(lroundf(d.ratesDps.y * 10.0f));
    t.yawRateDeciDps = static_cast<int16_t>(lroundf(d.ratesDps.z * 10.0f));
    t.altitudeCm = static_cast<int32_t>(lroundf(d.altitudeM * 100.0f));
    t.groundSpeedCmS = static_cast<uint16_t>(lroundf(d.groundSpeedMS * 100.0f));
    t.distanceFromHomeCm = static_cast<int32_t>(lroundf(d.distanceFromHomeM * 100.0f));
    t.gpsSatellites = d.gpsSatellites;
    t.gpsFixType = d.gpsFixType;
    t.latitudeE7 = d.latitudeE7;
    t.longitudeE7 = d.longitudeE7;
    t.linkRssiDbm = radio::lastRssiDbm();
    t.controlPacketsReceived = lastControlSecond.received;
    t.controlPacketsLost = lastControlSecond.lost;
    t.elevatorOut = out.elevator;
    t.rudderOut = out.rudder;
    t.throttleOut = out.throttle;
    t.flags = (lastArmed ? protocol::kTelemetryArmed : 0) |
              (lastStab ? protocol::kTelemetryStabilisation : 0) |
              (out.motorEnabled ? protocol::kTelemetryMotorEnabled : 0) |
              (out.failsafe ? protocol::kTelemetryFailsafe : 0) |
              (d.imuOk ? protocol::kTelemetryImuOk : 0) |
              (d.baroOk ? protocol::kTelemetryBaroOk : 0) |
              (d.gpsFix ? protocol::kTelemetryGpsFix : 0);
    protocol::seal(t, telemetrySequence++);
    radio::send(&t, sizeof(t));
}

void printStatus(uint32_t now, const FlightOutputs& out) {
    const SensorData& d = sensors.data();
    Serial.printf("start #%lu brownouts %lu | up %4lu s | %s rssi %4d rx %2u lost %2u | "
                  "motor %-10s | "
                  "imu %s roll %+6.1f pitch %+6.1f p %+6.1f q %+6.1f r %+6.1f | "
                  "baro %s alt %+6.2f m | "
                  "gps %s msg %5lu fix %u sat %2u %s spd %4.1f m/s home %6.1f m\n",
                  static_cast<unsigned long>(bootCount),
                  static_cast<unsigned long>(brownoutCount),
                  static_cast<unsigned long>(now / 1000),
                  out.failsafe ? "FAILSAFE" : "link OK ", radio::lastRssiDbm(),
                  lastControlSecond.received, lastControlSecond.lost,
                  out.motorEnabled ? "enabled" : (lastArmed ? "WAIT THR 0" : "off"),
                  d.imuOk ? "ok" : (sensors.imuPresent() ? "cal" : "MISSING"), d.rollDeg,
                  d.pitchDeg, d.ratesDps.x, d.ratesDps.y, d.ratesDps.z,
                  d.baroOk ? "ok" : (sensors.baroPresent() ? "cal" : "MISSING"), d.altitudeM, sensors.gpsPresent() ? "ok" : "MISSING",
                  static_cast<unsigned long>(d.gpsMessages), d.gpsFixType,
                  d.gpsSatellites, d.gpsFix ? "FIX" : "---",
                  d.groundSpeedMS, d.distanceFromHomeM);
}

void updateLed(uint32_t now, const FlightOutputs& out) {
    bool on;
    if (out.failsafe) {
        on = (now / 100) % 2 == 0;  // fast blink: no link
    } else if (out.motorEnabled) {
        on = true;  // steady: motor may run
    } else {
        on = (now / 500) % 2 == 0;  // slow blink: link OK, motor off
    }
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
}

}  // namespace

void setup() {
    // Outputs FIRST: the ESC must see "zero throttle" as early as possible.
    esc.begin(kPulseMinUs);
    elevator.begin(kPulseCenterUs);
    rudder.begin(kPulseCenterUs);

    pinMode(LED_BUILTIN, OUTPUT);
    countThisStart();

    // No waiting for a serial monitor: after a restart in the air (e.g. brownout) the
    // radio must be back as fast as possible. Without a monitor the messages below are
    // simply lost - the status line repeats every second anyway.
    Serial.begin(kSerialBaud);
    Serial.println();
    Serial.println("=== Flagship flight firmware - stage 3 (radio + sensors) ===");
    Serial.printf("Start #%lu, brownouts so far: %lu\n", static_cast<unsigned long>(bootCount),
                  static_cast<unsigned long>(brownoutCount));
    if (!radio::begin(&onRadioPacket)) {
        Serial.println("RADIO NOT WORKING - outputs stay in failsafe");
    }
    sensors.begin();
    Serial.println("Keep the plane still for 2 s (gyro calibration). PROPELLER OFF on the bench!");
}

void loop() {
    const uint32_t now = millis();

    // Take over a new packet from the radio callback (copy inside the critical section).
    protocol::ControlPacket packet{};
    bool hasPacket = false;
    portENTER_CRITICAL(&shared);
    if (packetPending) {
        packet = pendingPacket;
        packetPending = false;
        hasPacket = true;
    }
    const bool secondDone = controlStats.update(now);
    const LinkSecond second = controlStats.lastSecond();
    portEXIT_CRITICAL(&shared);

    if (secondDone) {
        lastControlSecond = second;
    }
    if (hasPacket) {
        const bool armedNow = (packet.flags & protocol::kFlagArmed) != 0;
        if (armedNow && !lastArmed) {
            sensors.onArmed();  // take-off point: altitude 0, GPS home here
        }
        lastArmed = armedNow;
        lastStab = (packet.flags & protocol::kFlagStabilisation) != 0;
        flightControl.onCommand(packet.elevator, packet.rudder, packet.throttle, lastArmed, now);
    }

    sensors.update(now);

    // Failsafe, interlock and clamping all happen in FlightControl (unit tested).
    const FlightOutputs out = flightControl.outputs(now);
    const int16_t elevatorCmd = kReverseElevator ? static_cast<int16_t>(-out.elevator) : out.elevator;
    const int16_t rudderCmd = kReverseRudder ? static_cast<int16_t>(-out.rudder) : out.rudder;
    elevator.writeMicroseconds(surfaceToPulseUs(elevatorCmd));
    rudder.writeMicroseconds(surfaceToPulseUs(rudderCmd));
    esc.writeMicroseconds(throttleToPulseUs(out.throttle));

    if (now - lastTelemetryMs >= protocol::kTelemetryIntervalMs) {
        lastTelemetryMs = now;
        sendTelemetry(now, out);
    }

    updateLed(now, out);

    if (Serial && now - lastStatusMs >= 1000) {
        lastStatusMs = now;
        printStatus(now, out);
    }

    delay(1);
}
