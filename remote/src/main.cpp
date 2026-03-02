#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "board.h"

static volatile bool sendComplete = false;
static volatile bool sendSuccess = false;

static void onSend(const uint8_t *mac, esp_now_send_status_t status) {
  sendSuccess = (status == ESP_NOW_SEND_SUCCESS);
  sendComplete = true;
}

static uint8_t readWakeButtons() {
  uint8_t btn = 0;
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO) {
    uint64_t status = esp_sleep_get_gpio_wakeup_status();
    if (status & (1ULL << BUTTON_1)) btn |= 1;
    if (status & (1ULL << BUTTON_2)) btn |= 2;
    if (status & (1ULL << BUTTON_3)) btn |= 4;
  }
  return btn;
}

static void configureGPIOWake() {
  gpio_config_t io_conf = {};
  io_conf.pin_bit_mask = (1ULL << BUTTON_1) | (1ULL << BUTTON_2) | (1ULL << BUTTON_3);
  io_conf.mode = GPIO_MODE_INPUT;
  io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
  io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
  gpio_config(&io_conf);

  esp_deep_sleep_enable_gpio_wakeup(
    (1ULL << BUTTON_1) | (1ULL << BUTTON_2) | (1ULL << BUTTON_3),
    ESP_GPIO_WAKEUP_GPIO_LOW
  );
}

static uint16_t readBatteryMv() {
  analogSetPinAttenuation(VBAT_PIN, ADC_6db);  // 0–2.2V range
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(VBAT_PIN);
  }
  return (uint16_t)((sum / 16) * VBAT_DIVIDER);
}

static bool sendButtonPress(uint8_t buttonMask, uint16_t batteryMv) {
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  esp_now_init();
  esp_now_register_send_cb(onSend);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BASE_MAC, 6);
  peer.channel = WIFI_CHANNEL;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  uint8_t payload[4] = {
    REMOTE_ID,
    buttonMask,
    (uint8_t)(batteryMv & 0xFF),
    (uint8_t)(batteryMv >> 8),
  };
  bool ok = false;

  for (int retry = 0; retry < MAX_RETRIES && !ok; retry++) {
    sendComplete = false;
    sendSuccess = false;
    esp_now_send(BASE_MAC, payload, sizeof(payload));

    for (int i = 0; i < SEND_TIMEOUT_MS && !sendComplete; i++) {
      delay(1);
    }
    ok = sendSuccess;
  }

  esp_now_deinit();
  WiFi.mode(WIFI_OFF);

  return ok;
}

void setup() {
  uint8_t buttons = readWakeButtons();

  if (buttons) {
    uint16_t batteryMv = readBatteryMv();
    sendButtonPress(buttons, batteryMv);
  }

  configureGPIOWake();

  // Wait for all buttons to be released before sleeping, otherwise the
  // GPIO wake triggers again immediately and sends a flood of messages.
  while (!gpio_get_level((gpio_num_t)BUTTON_1) ||
         !gpio_get_level((gpio_num_t)BUTTON_2) ||
         !gpio_get_level((gpio_num_t)BUTTON_3)) {
    delay(10);
  }
  delay(50);  // debounce settling

  esp_deep_sleep_start();
}

void loop() {
  // Never reached — device enters deep sleep in setup()
}
