#include "navigation.h"

#include <cmath>

namespace flagship::control {

float pressureToAltitudeM(float pressurePa, float referencePa) {
    if (pressurePa <= 0.0f || referencePa <= 0.0f) {
        return 0.0f;
    }
    return 44330.0f * (1.0f - std::pow(pressurePa / referencePa, 1.0f / 5.255f));
}

void BaroAltitude::addPressure(float pressurePa, float dtS) {
    if (pressurePa < 30000.0f || pressurePa > 120000.0f) {
        return;  // impossible value near the ground: sensor error, ignore
    }
    if (!ready()) {
        // Collect the reference pressure first.
        referenceSumPa_ += pressurePa;
        ++referenceCount_;
        referencePa_ = referenceSumPa_ / referenceCount_;
        smoothedPa_ = referencePa_;
        return;
    }
    // Exponential smoothing ("low-pass filter"): move a part of the way to the new
    // reading. The bigger dt compared to the time constant, the bigger the step.
    const float weight = dtS > 0.0f ? dtS / (kSmoothingTimeConstantS + dtS) : 0.0f;
    smoothedPa_ += weight * (pressurePa - smoothedPa_);
    if (zeroRequested_) {
        referencePa_ = smoothedPa_;
        zeroRequested_ = false;
    }
    altitudeM_ = pressureToAltitudeM(smoothedPa_, referencePa_);
}

float distanceM(int32_t lat1E7, int32_t lon1E7, int32_t lat2E7, int32_t lon2E7) {
    constexpr double kEarthRadiusM = 6371000.0;
    constexpr double kE7ToRad = 1e-7 * 3.14159265358979 / 180.0;
    // double: 1e-7 degrees (1 cm) would get lost in a float.
    const double lat1 = lat1E7 * kE7ToRad;
    const double lat2 = lat2E7 * kE7ToRad;
    const double dLat = static_cast<double>(lat2E7 - lat1E7) * kE7ToRad;
    const double dLon = static_cast<double>(lon2E7 - lon1E7) * kE7ToRad;
    const double north = dLat * kEarthRadiusM;
    const double east = dLon * std::cos((lat1 + lat2) / 2.0) * kEarthRadiusM;
    return static_cast<float>(std::sqrt(north * north + east * east));
}

void HomePosition::update(bool fixGood, int32_t latE7, int32_t lonE7, bool armedEdge) {
    if (!fixGood) {
        return;
    }
    if (!valid_ || armedEdge) {
        latE7_ = latE7;
        lonE7_ = lonE7;
        valid_ = true;
    }
}

float HomePosition::distanceFromHomeM(bool fixGood, int32_t latE7, int32_t lonE7) const {
    if (!valid_ || !fixGood) {
        return 0.0f;
    }
    return distanceM(latE7_, lonE7_, latE7, lonE7);
}

}  // namespace flagship::control
