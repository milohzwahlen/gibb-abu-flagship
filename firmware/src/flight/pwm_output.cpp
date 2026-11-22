#include "pwm_output.h"

#include "config.h"
#include "control.h"

namespace flagship::flight {

void PwmOutput::begin(uint16_t initialPulseUs) {
    ledcSetup(channel_, kPwmFrequencyHz, kPwmResolutionBits);
    // Set the duty before connecting the pin, so the very first pulse is already right.
    writeMicroseconds(initialPulseUs);
    ledcAttachPin(pin_, channel_);
}

void PwmOutput::writeMicroseconds(uint16_t pulseUs) {
    pulseUs_ = pulseUs;
    ledcWrite(channel_,
              control::pulseUsToDuty(pulseUs, kPwmPeriodUs, kPwmResolutionBits));
}

}  // namespace flagship::flight
