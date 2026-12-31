#pragma once
#define ESP_MAC_WIFI_STA 0
inline void esp_read_mac(uint8_t* m, int) { const uint8_t a[6] = {2, 0, 0, 0, 0x12, 0x34}; memcpy(m, a, 6); }
