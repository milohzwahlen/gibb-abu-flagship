// Radio link logic (stage 2): link statistics and the flagship's failsafe.
//
// Pure C++, no Arduino. Unit tested in test/test_link.

#pragma once

#include <cstdint>

#include "control.h"

namespace flagship::control {

// ---------------------------------------------------------------------------------
// Link statistics per second (for the range tests)
// ---------------------------------------------------------------------------------
//
// Every packet carries a sequence number that goes up by one per packet. If the receiver
// sees 10, 11, 14, then 12 and 13 were lost. LinkStats counts received and lost packets
// in windows of one second.
//
// Note: lost packets are only noticed when the next packet arrives, so after an outage
// they are counted in the second in which the link came back.
struct LinkSecond {
    uint16_t received = 0;
    uint16_t lost = 0;
};

class LinkStats {
public:
    // Gaps larger than this are not counted as loss: the sender was restarted (its
    // sequence starts again at 0) or the packet is an old duplicate.
    static constexpr uint16_t kResyncGap = 1000;

    void onPacket(uint16_t sequence);

    // Call regularly. Closes the current window after one second.
    // Returns true when a new second was completed (then lastSecond() is fresh).
    bool update(uint32_t nowMs);

    LinkSecond lastSecond() const { return last_; }

private:
    bool hasSequence_ = false;
    uint16_t lastSequence_ = 0;
    uint32_t windowStartMs_ = 0;
    LinkSecond current_;
    LinkSecond last_;
};

// ---------------------------------------------------------------------------------
// Flagship: commands from the radio -> outputs, with failsafe
// ---------------------------------------------------------------------------------
//
// Rules (CLAUDE.md hard constraint 5 and ADR-011):
//   1. No valid control packet for `linkTimeoutMs` -> FAILSAFE: throttle 0, surfaces
//      neutral. This is also the state after power-up (no packet yet).
//   2. The motor runs only while the ground station says "armed".
//   3. Motor interlock: after power-up or after a disarm, the motor is only enabled
//      again when a packet arrives that is armed AND has throttle 0. So the motor can
//      never start at high throttle by surprise (e.g. ground station switched on with
//      the throttle up).
//   4. A short link loss does NOT need a new arming: when the link comes back, the
//      motor continues with the received throttle (important in the air).
struct FlightOutputs {
    int16_t elevator = 0;   // -1000 .. +1000
    int16_t rudder = 0;     // -1000 .. +1000
    uint16_t throttle = 0;  // 0 .. 1000
    bool failsafe = true;
    bool motorEnabled = false;
};

class FlightControl {
public:
    explicit FlightControl(uint32_t linkTimeoutMs) : watchdog_(linkTimeoutMs) {}

    // Feed every valid control packet.
    void onCommand(int16_t elevator, int16_t rudder, uint16_t throttle, bool armed,
                   uint32_t nowMs);

    FlightOutputs outputs(uint32_t nowMs) const;

private:
    LinkWatchdog watchdog_;
    int16_t elevator_ = 0;
    int16_t rudder_ = 0;
    uint16_t throttle_ = 0;
    bool motorEnabled_ = false;
};

}  // namespace flagship::control
