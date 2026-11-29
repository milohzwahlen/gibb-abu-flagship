// Ground station firmware - STAGE 3: radio link + flight log.
//
// What it does:
//   1. at start-up it measures the rest position (centre) of every stick axis
//      -> do NOT touch the sticks during the first second
//   2. 50 times per second: read sticks and buttons, send a control packet (ESP-NOW)
//   3. receives the telemetry of the flagship (10 per second)
//   4. once per second prints one CSV line with the link statistics (for range tests)
//   5. range test marks: type a text in the serial monitor and press Enter (e.g. "50m")
//      -> a line "# mark,<time_s>,50m" appears in the log (see tools/range_summary.py)
//   6. FLIGHT LOG: every telemetry packet (10 per second) as one line starting with "T,"
//      (attitude, rates, altitude, GPS, link, commands and outputs). Record with
//      `pio device monitor -f log2file` - everything is collected automatically.
//
// Controls (ADR-006):
//   joystick 1 (right): left/right = rudder, up/down = elevator, press = stabilisation
//   joystick 2 (left):  up/down = throttle (incremental), press = ARM / MOTOR KILL
//
// Built-in LED: on = telemetry from the flagship arrives (link OK), blinking = no link.
//
// Bench test: docs/bench-tests.md, test L1. Range tests: L2.

#include <Arduino.h>

#include "../common/radio.h"
#include "config.h"
#include "control.h"
#include "ground_controls.h"
#include "link.h"
#include "protocol.h"

namespace {

using namespace flagship::ground;
using flagship::control::AxisCalibration;
using flagship::control::axisToCommand;
using flagship::control::GroundControls;
using flagship::control::LinkStats;
namespace protocol = flagship::protocol;
namespace radio = flagship::radio;

struct Axis {
    const char* name;
    uint8_t pin;
    AxisCalibration calibration;
};

Axis rudderAxis{"rudder", kPinStickRudder, {}};
Axis elevatorAxis{"elevator", kPinStickElevator, {}};
Axis throttleAxis{"throttle", kPinStickThrottle, {}};
Axis* const axes[] = {&rudderAxis, &elevatorAxis, &throttleAxis};

GroundControls controls(kThrottleFullScaleMs);

// --- data shared with the radio callback --------------------------------------------
//
// The receive callback runs in the Wi-Fi task, at the same time as loop(). If both
// touched the same variables at once, loop() could read half-updated values. A
// "critical section" (portENTER_CRITICAL / portEXIT_CRITICAL) makes sure only one of
// them works on these variables at a time. Keep the code inside it very short.
portMUX_TYPE shared = portMUX_INITIALIZER_UNLOCKED;
protocol::TelemetryPacket lastTelemetry{};
uint32_t lastTelemetryMs = 0;
bool telemetryEverReceived = false;
uint32_t telemetryCount = 0;  // increases with every valid telemetry packet
LinkStats telemetryStats;

void onRadioPacket(const uint8_t* data, int length) {
    protocol::TelemetryPacket packet;
    if (!protocol::decode(data, static_cast<size_t>(length), packet)) {
        return;  // not a valid telemetry packet (e.g. our own type, or noise)
    }
    const uint32_t now = millis();
    portENTER_CRITICAL(&shared);
    lastTelemetry = packet;
    lastTelemetryMs = now;
    telemetryEverReceived = true;
    ++telemetryCount;
    telemetryStats.onPacket(packet.header.sequence);
    portEXIT_CRITICAL(&shared);
}

// --- sticks -----------------------------------------------------------------------------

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
    for (Axis* axis : axes) {
        uint32_t sum = 0;
        constexpr int kReadings = 50;
        for (int i = 0; i < kReadings; ++i) {
            sum += readAveraged(axis->pin);
            delay(10);
        }
        axis->calibration.center = static_cast<uint16_t>(sum / kReadings);
        Serial.printf("  %-8s centre = %u\n", axis->name, axis->calibration.center);
    }
}

int16_t readAxis(const Axis& axis) {
    return axisToCommand(readAveraged(axis.pin), axis.calibration);
}

bool isPressed(uint8_t pin) {
    return digitalRead(pin) == LOW;  // INPUT_PULLUP: pressed connects the pin to GND
}

// --- serial output ------------------------------------------------------------------

constexpr const char* kCsvHeader =
    "time_s,link,ctrl_rssi_dbm,ctrl_rx,ctrl_lost,tlm_rssi_dbm,tlm_rx,tlm_lost,"
    "armed,stab,cmd_elev,cmd_rud,cmd_thr,out_elev,out_rud,out_thr,motor_enabled,failsafe";

// Flight log: one line per telemetry packet. Units are converted to readable ones
// (degrees, m, m/s) so the file can be opened directly in a spreadsheet.
constexpr const char* kFlightLogHeader =
    "T,ground_ms,plane_ms,seq,roll_deg,pitch_deg,p_dps,q_dps,r_dps,alt_m,speed_ms,"
    "home_m,sats,fix,lat,lon,rssi_dbm,ctrl_rx,ctrl_lost,cmd_elev,cmd_rud,cmd_thr,"
    "out_elev,out_rud,out_thr,armed,stab,motor_enabled,failsafe,imu_ok,baro_ok,gps_fix,"
    "stab_active";

void printFlightLogLine(uint32_t groundMs, const protocol::TelemetryPacket& t,
                        const protocol::ControlPacket& sent) {
    const auto flag = [&](uint8_t bit) { return (t.flags & bit) ? 1 : 0; };
    Serial.printf("T,%lu,%lu,%u,%.2f,%.2f,%.1f,%.1f,%.1f,%.2f,%.2f,%.1f,%u,%u,%.7f,%.7f,"
                  "%d,%u,%u,%d,%d,%u,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d\n",
                  static_cast<unsigned long>(groundMs), static_cast<unsigned long>(t.uptimeMs),
                  t.header.sequence, t.rollCentiDeg / 100.0, t.pitchCentiDeg / 100.0,
                  t.rollRateDeciDps / 10.0, t.pitchRateDeciDps / 10.0, t.yawRateDeciDps / 10.0,
                  t.altitudeCm / 100.0, t.groundSpeedCmS / 100.0, t.distanceFromHomeCm / 100.0,
                  t.gpsSatellites, t.gpsFixType, t.latitudeE7 / 1e7, t.longitudeE7 / 1e7,
                  t.linkRssiDbm, t.controlPacketsReceived, t.controlPacketsLost, sent.elevator,
                  sent.rudder, sent.throttle, t.elevatorOut, t.rudderOut, t.throttleOut,
                  flag(protocol::kTelemetryArmed), flag(protocol::kTelemetryStabilisation),
                  flag(protocol::kTelemetryMotorEnabled), flag(protocol::kTelemetryFailsafe),
                  flag(protocol::kTelemetryImuOk), flag(protocol::kTelemetryBaroOk),
                  flag(protocol::kTelemetryGpsFix), flag(protocol::kTelemetryStabActive));
}

void printCsvLine(uint32_t now, const protocol::ControlPacket& sent, bool linkOk,
                  const protocol::TelemetryPacket& t, uint16_t tlmRx, uint16_t tlmLost) {
    static uint32_t lines = 0;
    if (lines++ % 30 == 0) {
        Serial.println(kCsvHeader);  // repeat the headers so they are always on screen
        Serial.println(kFlightLogHeader);
    }
    // Values measured by the flagship are only meaningful while the link is OK.
    Serial.printf("%lu,%s,%d,%u,%u,%d,%u,%u,%d,%d,%d,%d,%u,%d,%d,%u,%d,%d\n",
                  static_cast<unsigned long>(now / 1000), linkOk ? "OK" : "LOST",
                  linkOk ? t.linkRssiDbm : 0, linkOk ? t.controlPacketsReceived : 0,
                  linkOk ? t.controlPacketsLost : 0,
                  radio::lastRssiDbm(), tlmRx, tlmLost,
                  (sent.flags & protocol::kFlagArmed) ? 1 : 0,
                  (sent.flags & protocol::kFlagStabilisation) ? 1 : 0, sent.elevator,
                  sent.rudder, sent.throttle, linkOk ? t.elevatorOut : 0,
                  linkOk ? t.rudderOut : 0, linkOk ? t.throttleOut : 0,
                  (linkOk && (t.flags & protocol::kTelemetryMotorEnabled)) ? 1 : 0,
                  linkOk ? ((t.flags & protocol::kTelemetryFailsafe) ? 1 : 0) : 1);
}

// Range test marks: collects typed characters until Enter, then prints them as a
// comment line. The marks split the log into measurements (one per distance).
void handleMarkInput(uint32_t now) {
    static char text[32];
    static size_t length = 0;
    while (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\r' || c == '\n') {
            if (length > 0) {
                text[length] = '\0';
                Serial.printf("# mark,%lu,%s\n", static_cast<unsigned long>(now / 1000), text);
                length = 0;
            }
        } else if (length < sizeof(text) - 1 && c != ',') {
            text[length++] = c;  // commas would break the CSV, so they are skipped
        }
    }
}

uint32_t lastSendMs = 0;
uint32_t printedTelemetryCount = 0;
uint16_t sequence = 0;
protocol::ControlPacket lastSent{};
bool wasArmed = false;
bool wasStab = false;

}  // namespace

void setup() {
    Serial.begin(kSerialBaud);
    const uint32_t start = millis();
    while (!Serial && millis() - start < 3000) {
        delay(10);
    }

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(kPinButtonStab, INPUT_PULLUP);
    pinMode(kPinButtonArm, INPUT_PULLUP);
    analogReadResolution(12);  // 0..4095

    rudderAxis.calibration.inverted = kInvertRudderStick;
    elevatorAxis.calibration.inverted = kInvertElevatorStick;
    throttleAxis.calibration.inverted = kInvertThrottleStick;

    Serial.println();
    Serial.println("=== Flagship ground station - stage 3 (radio link + flight log) ===");
    calibrateCenters();
    if (!radio::begin(&onRadioPacket)) {
        Serial.println("RADIO NOT WORKING - check the messages above");
    }
    Serial.println("Press joystick 2 = ARM / KILL, joystick 1 = stabilisation on/off");
}

void loop() {
    const uint32_t now = millis();

    // 50 times per second: read inputs and send a control packet.
    if (now - lastSendMs >= protocol::kControlIntervalMs) {
        lastSendMs = now;

        controls.update(isPressed(kPinButtonStab), isPressed(kPinButtonArm),
                        readAxis(throttleAxis), now);

        protocol::ControlPacket packet{};
        packet.elevator = readAxis(elevatorAxis);
        packet.rudder = readAxis(rudderAxis);
        packet.throttle = controls.throttle();
        packet.flags = (controls.armed() ? protocol::kFlagArmed : 0) |
                       (controls.stabilisation() ? protocol::kFlagStabilisation : 0);
        protocol::seal(packet, sequence++);
        radio::send(&packet, sizeof(packet));
        lastSent = packet;

        // Report switch changes immediately (not only once per second).
        if (controls.armed() != wasArmed) {
            wasArmed = controls.armed();
            Serial.println(wasArmed ? "> ARMED (throttle starts at 0)" : "> DISARMED - motor off");
        }
        if (controls.stabilisation() != wasStab) {
            wasStab = controls.stabilisation();
            Serial.println(wasStab ? "> stabilisation ON" : "> stabilisation OFF");
        }
    }

    // Copy the shared data out of the critical section, then work with the copies.
    portENTER_CRITICAL(&shared);
    const protocol::TelemetryPacket telemetry = lastTelemetry;
    // Signed difference: the callback may have stored a time a bit newer than `now`.
    const bool linkOk = telemetryEverReceived &&
                        static_cast<int32_t>(now - lastTelemetryMs) <=
                            static_cast<int32_t>(kTelemetryTimeoutMs);
    const bool secondDone = telemetryStats.update(now);
    const flagship::control::LinkSecond tlm = telemetryStats.lastSecond();
    const uint32_t count = telemetryCount;
    portEXIT_CRITICAL(&shared);

    if (count != printedTelemetryCount) {
        printedTelemetryCount = count;
        printFlightLogLine(now, telemetry, lastSent);
    }

    handleMarkInput(now);

    if (secondDone) {
        printCsvLine(now, lastSent, linkOk, telemetry, tlm.received, tlm.lost);
    }

    digitalWrite(LED_BUILTIN, (linkOk || (now / 250) % 2 == 0) ? HIGH : LOW);
    delay(1);
}
