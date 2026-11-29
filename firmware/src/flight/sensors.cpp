#include "sensors.h"

#include <SparkFun_BMP581_Arduino_Library.h>
#include <SparkFun_LSM6DSV16X.h>
#include <SparkFun_u-blox_GNSS_Arduino_Library.h>
#include <Wire.h>

#include "config.h"

namespace flagship::flight {

namespace {

SparkFun_LSM6DSV16X imu;
BMP581 barometer;
SFE_UBLOX_GNSS gps;

constexpr uint32_t kBaroIntervalMs = 40;     // 25 Hz (sensor set to 25 Hz)
constexpr uint32_t kGpsPollIntervalMs = 20;  // look for new GPS data 50x per second
constexpr uint8_t kGpsMinSatellites = 5;

constexpr int kInitAttempts = 3;

// Frees a "stuck" I2C bus. If the Nano restarts in the middle of a transfer (e.g. after
// an upload, while the sensors stay powered), a sensor may still be sending a byte and
// hold the data line SDA low. Then nobody can talk on the bus. Toggling the clock line
// SCL up to 9 times lets the sensor finish its byte and release SDA.
// OUTPUT_OPEN_DRAIN: the pin only pulls the line low, "high" comes from the pull-up
// resistors on the sensor boards - like the I2C hardware itself does it.
void clearI2cBus() {
    pinMode(A4, INPUT_PULLUP);       // SDA
    pinMode(A5, OUTPUT_OPEN_DRAIN);  // SCL
    digitalWrite(A5, HIGH);
    for (int i = 0; i < 9 && digitalRead(A4) == LOW; ++i) {
        digitalWrite(A5, LOW);
        delayMicroseconds(5);
        digitalWrite(A5, HIGH);
        delayMicroseconds(5);
    }
}

// Returns nullptr when the IMU is ready, otherwise what went wrong (for the monitor).
const char* beginImu() {
    if (!imu.begin(kI2cAddressImu)) {
        return "no answer at 0x6B";
    }
    imu.deviceReset();
    const uint32_t start = millis();
    while (!imu.getDeviceReset()) {
        if (millis() - start > 200) {
            return "reset timeout";
        }
        delay(1);
    }
    imu.enableBlockDataUpdate();  // never read half-updated values
    // 240 measurements per second. Accelerometer +/-16 g (hand launch, hard landing),
    // gyroscope +/-2000 degrees per second (fast rolls).
    imu.setAccelDataRate(LSM6DSV16X_ODR_AT_240Hz);
    imu.setAccelFullScale(LSM6DSV16X_16g);
    imu.setGyroDataRate(LSM6DSV16X_ODR_AT_240Hz);
    imu.setGyroFullScale(LSM6DSV16X_2000dps);
    // On-chip low-pass filters: remove vibration of the motor from the readings.
    imu.enableFilterSettling();
    imu.enableAccelLP2Filter();
    imu.setAccelLP2Bandwidth(LSM6DSV16X_XL_STRONG);
    imu.enableGyroLP1Filter();
    imu.setGyroLP1Bandwidth(LSM6DSV16X_GY_ULTRA_LIGHT);
    return nullptr;
}

bool beginBaro() {
    if (barometer.beginI2C(kI2cAddressBaro) != BMP5_OK) {
        return false;
    }
    // Oversampling = the sensor measures several times and averages (less noise).
    bmp5_osr_odr_press_config osr = {};
    osr.osr_t = BMP5_OVERSAMPLING_2X;
    osr.osr_p = BMP5_OVERSAMPLING_16X;
    barometer.setOSRMultipliers(&osr);
    barometer.setODRFrequency(BMP5_ODR_25_HZ);
    return true;
}

bool beginGps() {
    if (!gps.begin(Wire, kI2cAddressGps)) {
        return false;
    }
    gps.setI2COutput(COM_TYPE_UBX);          // binary UBX messages only (no NMEA text)
    gps.setNavigationFrequency(5);           // 5 position updates per second
    gps.setDynamicModel(DYN_MODEL_AIRBORNE1g);  // tell the GPS it is in a small aircraft
    gps.setAutoPVT(true);                    // GPS sends position on its own, no waiting
    return true;
}

}  // namespace

void Sensors::begin() {
    clearI2cBus();
    Wire.begin();  // SDA = A4, SCL = A5
    Wire.setClock(400000);

    // Up to 3 attempts per sensor: on 29 Nov the IMU was once MISSING after an upload
    // and fine after the next power-up (probably a stuck bus, see clearI2cBus()).
    for (int attempt = 1; attempt <= kInitAttempts && !imuPresent_; ++attempt) {
        const char* error = beginImu();
        imuPresent_ = error == nullptr;
        if (!imuPresent_) {
            Serial.printf("sensors: IMU attempt %d failed: %s\n", attempt, error);
            delay(50);
        }
    }
    for (int attempt = 1; attempt <= kInitAttempts && !baroPresent_; ++attempt) {
        baroPresent_ = beginBaro();
        if (!baroPresent_) {
            delay(50);
        }
    }
    for (int attempt = 1; attempt <= kInitAttempts && !gpsPresent_; ++attempt) {
        gpsPresent_ = beginGps();
        if (!gpsPresent_) {
            delay(50);
        }
    }

    Serial.printf("sensors: IMU %s, barometer %s, GPS %s\n", imuPresent_ ? "ok" : "MISSING",
                  baroPresent_ ? "ok" : "MISSING", gpsPresent_ ? "ok" : "MISSING");
    lastImuMicros_ = micros();
}

void Sensors::onArmed() {
    baro_.zero();
    armedEdge_ = true;  // home is set at the next good GPS position
}

void Sensors::update(uint32_t nowMs) {
    if (imuPresent_) {
        updateImu();
    }
    if (baroPresent_) {
        updateBaro(nowMs);
    }
    if (gpsPresent_) {
        updateGps(nowMs);
    }
}

void Sensors::updateImu() {
    if (!imu.checkStatus()) {
        return;  // no new measurement yet
    }
    sfe_lsm_data_t accel;  // milli-g
    sfe_lsm_data_t gyro;   // milli-degrees per second
    if (!imu.getAccel(&accel) || !imu.getGyro(&gyro)) {
        return;
    }
    const uint32_t now = micros();
    const float dtS = static_cast<float>(now - lastImuMicros_) * 1e-6f;
    lastImuMicros_ = now;

    const control::Vec3 accelG = control::sensorToBody(
        {accel.xData / 1000.0f, accel.yData / 1000.0f, accel.zData / 1000.0f}, kImuAxes);
    const control::Vec3 gyroRaw = control::sensorToBody(
        {gyro.xData / 1000.0f, gyro.yData / 1000.0f, gyro.zData / 1000.0f}, kImuAxes);

    // First second after power-up: measure the gyroscope's zero point (keep still!).
    if (!gyroBias_.done()) {
        gyroBias_.addSample(gyroRaw);
        return;
    }
    const control::Vec3 rates = gyroBias_.correct(gyroRaw);
    attitude_.update(accelG, rates, dtS);

    data_.imuOk = attitude_.initialised();
    data_.rollDeg = attitude_.rollDeg() - kRollTrimDeg;
    data_.pitchDeg = attitude_.pitchDeg() - kPitchTrimDeg;
    data_.ratesDps = rates;
}

void Sensors::updateBaro(uint32_t nowMs) {
    if (nowMs - lastBaroMs_ < kBaroIntervalMs) {
        return;
    }
    const float dtS = lastBaroMs_ == 0 ? 0.0f : (nowMs - lastBaroMs_) / 1000.0f;
    lastBaroMs_ = nowMs;
    bmp5_sensor_data reading = {};
    if (barometer.getSensorData(&reading) != BMP5_OK) {
        return;
    }
    baro_.addPressure(reading.pressure, dtS);  // Pa
    data_.baroOk = baro_.ready();
    data_.altitudeM = baro_.altitudeM();
}

void Sensors::updateGps(uint32_t nowMs) {
    if (nowMs - lastGpsPollMs_ < kGpsPollIntervalMs) {
        return;
    }
    lastGpsPollMs_ = nowMs;
    if (!gps.getPVT()) {
        return;  // no new position yet (with autoPVT this does not wait)
    }
    ++data_.gpsMessages;
    data_.gpsFixType = gps.getFixType();
    data_.gpsSatellites = gps.getSIV();
    data_.latitudeE7 = gps.getLatitude();
    data_.longitudeE7 = gps.getLongitude();
    data_.groundSpeedMS = gps.getGroundSpeed() / 1000.0f;  // mm/s -> m/s
    data_.gpsFix = data_.gpsFixType >= 3 && data_.gpsSatellites >= kGpsMinSatellites;

    home_.update(data_.gpsFix, data_.latitudeE7, data_.longitudeE7, armedEdge_);
    if (data_.gpsFix) {
        armedEdge_ = false;
    }
    data_.distanceFromHomeM =
        home_.distanceFromHomeM(data_.gpsFix, data_.latitudeE7, data_.longitudeE7);
}

}  // namespace flagship::flight
