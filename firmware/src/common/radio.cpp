#include "radio.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "protocol.h"

namespace flagship::radio {

namespace {

const uint8_t kBroadcastAddress[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

ReceiveHandler userHandler = nullptr;
volatile int8_t rssiDbm = 0;
volatile uint32_t rssiMs = 0;  // when rssiDbm was measured (millis)

// An RSSI value older than this is reported as 0 ("nothing received"), so a lost link
// never shows an old, good-looking signal strength.
constexpr uint32_t kRssiMaxAgeMs = 1000;

void onReceive(const uint8_t* /*mac*/, const uint8_t* data, int length) {
    if (userHandler != nullptr) {
        userHandler(data, length);
    }
}

// RSSI ("received signal strength indicator").
//
// In this Arduino core version the ESP-NOW receive callback does not tell us the
// signal strength. Workaround: "promiscuous mode" lets us look at every Wi-Fi frame the
// radio receives, including its RSSI. ESP-NOW packets are a special kind of Wi-Fi
// management frame ("vendor-specific action frame" with Espressif's ID 18:FE:34). We
// pick those out and remember their RSSI. (Frames of other ESP-NOW devices nearby
// would also count - acceptable for our range tests.)
void IRAM_ATTR onAnyFrame(void* buffer, wifi_promiscuous_pkt_type_t type) {
    if (type != WIFI_PKT_MGMT) {
        return;
    }
    const auto* packet = static_cast<const wifi_promiscuous_pkt_t*>(buffer);
    const uint8_t* frame = packet->payload;
    // Byte 0: frame type/subtype, 0xD0 = action frame. After the 24-byte Wi-Fi header:
    // category 127 (vendor specific) and the vendor ID 18:FE:34 (Espressif).
    if (packet->rx_ctrl.sig_len < 28 || frame[0] != 0xD0 || frame[24] != 127 ||
        frame[25] != 0x18 || frame[26] != 0xFE || frame[27] != 0x34) {
        return;
    }
    rssiDbm = static_cast<int8_t>(packet->rx_ctrl.rssi);
    rssiMs = millis();
}

}  // namespace

bool begin(ReceiveHandler handler) {
    userHandler = handler;

    // Station mode without connecting to any network: we only need the radio.
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    // RSSI sniffer (see above). Only management frames are passed to us.
    wifi_promiscuous_filter_t filter = {};
    filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(&onAnyFrame);
    esp_wifi_set_promiscuous(true);

    // Both boards must use the same channel.
    if (esp_wifi_set_channel(protocol::kRadioChannel, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
        Serial.println("radio: setting the Wi-Fi channel FAILED");
        return false;
    }

    if (esp_now_init() != ESP_OK) {
        Serial.println("radio: esp_now_init FAILED");
        return false;
    }
    esp_now_register_recv_cb(&onReceive);

    // To send broadcasts, the broadcast address must be registered as a "peer".
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, kBroadcastAddress, sizeof(kBroadcastAddress));
    peer.channel = protocol::kRadioChannel;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;
    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("radio: adding broadcast peer FAILED");
        return false;
    }

    Serial.printf("radio: ESP-NOW ready on channel %u, my MAC %s\n",
                  static_cast<unsigned>(protocol::kRadioChannel), WiFi.macAddress().c_str());
    return true;
}

bool send(const void* data, size_t length) {
    return esp_now_send(kBroadcastAddress, static_cast<const uint8_t*>(data), length) == ESP_OK;
}

int8_t lastRssiDbm() {
    const uint32_t measuredMs = rssiMs;
    const int8_t value = rssiDbm;
    const int32_t ageMs = static_cast<int32_t>(millis() - measuredMs);
    if (measuredMs == 0 || ageMs > static_cast<int32_t>(kRssiMaxAgeMs)) {
        return 0;
    }
    return value;
}

}  // namespace flagship::radio
