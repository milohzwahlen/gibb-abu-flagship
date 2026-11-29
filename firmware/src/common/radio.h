// ESP-NOW radio, shared by both firmwares (hardware access, therefore not in lib/).
//
// ESP-NOW sends small packets (max. 250 bytes) directly from one ESP32 to another over
// the built-in Wi-Fi radio - no router, no connection set-up. We use BROADCAST: every
// packet goes to the address FF:FF:FF:FF:FF:FF, so no board needs to know the other's
// MAC address (ADR-011). Packets that are not ours are thrown away by protocol::decode()
// (wrong length, version, type or checksum).
//
// Broadcast packets are sent exactly once (no automatic repetition). That is what we
// want: for control, an old repeated packet is worse than the next fresh one, and the
// range tests measure the real packet loss.

#pragma once

#include <Arduino.h>

namespace flagship::radio {

// Called for every received packet. ATTENTION: it runs in the Wi-Fi task, not in
// loop(), so it must be short and must protect shared variables (see main.cpp).
using ReceiveHandler = void (*)(const uint8_t* data, int length);

// Starts Wi-Fi in station mode on protocol::kRadioChannel, ESP-NOW and the RSSI
// measurement. Returns false if something failed (message on the serial monitor).
bool begin(ReceiveHandler handler);

// Sends one packet to everyone (broadcast). Returns false if it could not be queued.
bool send(const void* data, size_t length);

// Signal strength of the last ESP-NOW packet received, in dBm (negative: -30 = very
// strong, -90 = at the limit). 0 means "nothing received in the last second".
int8_t lastRssiDbm();

}  // namespace flagship::radio
