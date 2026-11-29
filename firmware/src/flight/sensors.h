// Sensors of the flagship (stage 3): IMU, barometer, GPS on the I2C bus (Qwiic).
//
// This file only talks to the hardware (SparkFun libraries). The calculations -
// attitude, altitude, distance - are in lib/control (attitude.h, navigation.h) and are
// unit tested on the PC.
//
// I2C: all three sensors share two wires, SDA (data, A4) and SCL (clock, A5). Every
// sensor has its own address (0x6B IMU, 0x47 barometer, 0x42 GPS), so the Nano can
// talk to one at a time. We run the bus at 400 kHz ("fast mode").

#pragma once

#include <Arduino.h>

#include "attitude.h"
#include "navigation.h"

namespace flagship::flight {

struct SensorData {
    // IMU
    bool imuOk = false;          // sensor answers and the attitude is initialised
    float rollDeg = 0.0f;
    float pitchDeg = 0.0f;
    control::Vec3 ratesDps;      // body rates p, q, r (bias removed)
    // Barometer
    bool baroOk = false;         // sensor answers and the reference is set
    float altitudeM = 0.0f;      // relative to the take-off point
    // GPS
    bool gpsFix = false;         // 3D fix with enough satellites
    uint8_t gpsFixType = 0;
    uint8_t gpsSatellites = 0;
    int32_t latitudeE7 = 0;
    int32_t longitudeE7 = 0;
    float groundSpeedMS = 0.0f;
    float distanceFromHomeM = 0.0f;
    // Number of position messages received from the GPS since power-up. Tells "GPS
    // talks, but sees no satellites" (count rises, sat 0) apart from "GPS sends
    // nothing" (count stays 0).
    uint32_t gpsMessages = 0;
};

class Sensors {
public:
    // Initialises the bus and all sensors. A missing sensor is reported on the serial
    // monitor and then simply skipped - the plane must still fly without it.
    void begin();

    // Call as often as possible from loop(). Reads whatever has new data.
    void update(uint32_t nowMs);

    // Call in the moment the plane is armed: altitude and home are set to "here".
    void onArmed();

    const SensorData& data() const { return data_; }
    bool imuPresent() const { return imuPresent_; }
    bool baroPresent() const { return baroPresent_; }
    bool gpsPresent() const { return gpsPresent_; }

private:
    void updateImu();
    void updateBaro(uint32_t nowMs);
    void updateGps(uint32_t nowMs);

    bool imuPresent_ = false;
    bool baroPresent_ = false;
    bool gpsPresent_ = false;

    control::AttitudeEstimator attitude_;
    control::GyroBias gyroBias_;
    control::BaroAltitude baro_;
    control::HomePosition home_;

    uint32_t lastImuMicros_ = 0;
    uint32_t lastBaroMs_ = 0;
    uint32_t lastGpsPollMs_ = 0;
    bool armedEdge_ = false;

    SensorData data_;
};

}  // namespace flagship::flight
