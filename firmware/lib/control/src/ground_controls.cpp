#include "ground_controls.h"

namespace flagship::control {

bool Button::pressedEdge(bool pressedNow, uint32_t nowMs) {
    if (pressedNow == state_) {
        return false;
    }
    if (hasChanged_ && static_cast<uint32_t>(nowMs - lastChangeMs_) < kDebounceMs) {
        return false;  // still bouncing: ignore
    }
    state_ = pressedNow;
    hasChanged_ = true;
    lastChangeMs_ = nowMs;
    return pressedNow;
}

void GroundControls::update(bool stabPressed, bool armPressed, int16_t throttleStick,
                            uint32_t nowMs) {
    const uint32_t dtMs = hasLastUpdate_ ? static_cast<uint32_t>(nowMs - lastUpdateMs_) : 0;
    hasLastUpdate_ = true;
    lastUpdateMs_ = nowMs;

    if (stabButton_.pressedEdge(stabPressed, nowMs)) {
        stabilisation_ = !stabilisation_;
    }
    if (armButton_.pressedEdge(armPressed, nowMs)) {
        armed_ = !armed_;
    }

    if (armed_) {
        throttle_.update(throttleStick, dtMs);
    } else {
        throttle_.reset();
    }
}

}  // namespace flagship::control
