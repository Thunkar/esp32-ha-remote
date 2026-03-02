#pragma once

//*******  Pin definitions  ***************

const int BUTTON_1 = 3;
const int BUTTON_2 = 4;
const int BUTTON_3 = 5;
const int LED = 8;

//*******  ESP-NOW configuration  ***************

// Base station MAC address — read from base station logs after flashing
// Example: {0x28, 0x37, 0x2F, 0x57, 0x1C, 0xD8}
const uint8_t BASE_MAC[] = {0xF0, 0xF5, 0xBD, 0xFB, 0xA1, 0xD8};

// WiFi channel — must match the base station's AP channel (check router or base station logs)
const uint8_t WIFI_CHANNEL = 13;

// Unique ID for this remote (1-255). Each remote needs a different ID.
const uint8_t REMOTE_ID = 1;

//*******  Battery ADC  ***************

// Voltage divider: R1 = R2 = 1MΩ from BAT+ to GND, ADC at midpoint.
// Optional: 100nF ceramic cap across R2 to help ADC settle at high source impedance.
const int VBAT_PIN = 1;
const float VBAT_DIVIDER = 2.0f;  // R1 = R2, output = Vbat / 2

//*******  Timing  ***************

const int SEND_TIMEOUT_MS = 100;
const int MAX_RETRIES = 3;
