// Altitude and GPS position logic (stage 3).
//
// Pure C++, no Arduino. Unit tested in test/test_sensors.

#pragma once

#include <cstdint>

namespace flagship::control {

// ---------------------------------------------------------------------------------
// Barometric altitude
// ---------------------------------------------------------------------------------
//
// Air pressure drops by about 12 Pa per metre of height near the ground. The standard
// "barometric formula" turns the ratio of two pressures into a height difference:
//   h = 44330 m * (1 - (p / p0) ^ (1 / 5.255))
// p0 is the pressure at the reference point (take-off). Absolute height above sea
// level is not needed - and would be wrong anyway, because p0 changes with the weather.
float pressureToAltitudeM(float pressurePa, float referencePa);

// Smooths the altitude (the sensor's readings jitter by a few centimetres) and keeps
// the reference pressure. The reference is the average of the first readings after
// power-up and can be set again with zero() (we do that when the plane is armed, so
// the altitude is relative to the take-off point).
class BaroAltitude {
public:
    static constexpr float kSmoothingTimeConstantS = 0.3f;
    static constexpr uint16_t kReferenceSamples = 25;  // ~1 s at 25 Hz

    void addPressure(float pressurePa, float dtS);
    void zero() { zeroRequested_ = true; }

    bool ready() const { return referenceCount_ >= kReferenceSamples; }
    float altitudeM() const { return altitudeM_; }

private:
    float referenceSumPa_ = 0.0f;
    uint16_t referenceCount_ = 0;
    float referencePa_ = 0.0f;
    float smoothedPa_ = 0.0f;
    float altitudeM_ = 0.0f;
    bool zeroRequested_ = false;
};

// ---------------------------------------------------------------------------------
// GPS distance
// ---------------------------------------------------------------------------------
//
// The GPS gives latitude and longitude in units of 1e-7 degrees. For short distances
// (a few kilometres) the earth can be treated as flat: one degree of latitude is always
// ~111 km, one degree of longitude is ~111 km * cos(latitude) (the lines of longitude
// come closer towards the poles).
float distanceM(int32_t lat1E7, int32_t lon1E7, int32_t lat2E7, int32_t lon2E7);

// The take-off point ("home"). Set at the first good GPS fix, and again every time the
// plane is armed with a good fix (that is where it takes off).
class HomePosition {
public:
    // fixGood: 3D fix with enough satellites. armedEdge: true in the moment of arming.
    void update(bool fixGood, int32_t latE7, int32_t lonE7, bool armedEdge);

    bool valid() const { return valid_; }
    // Distance from home in metres, 0 if home or the fix is not valid.
    float distanceFromHomeM(bool fixGood, int32_t latE7, int32_t lonE7) const;

private:
    bool valid_ = false;
    int32_t latE7_ = 0;
    int32_t lonE7_ = 0;
};

}  // namespace flagship::control
