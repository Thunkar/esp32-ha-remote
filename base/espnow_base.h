#pragma once

#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_log.h>
#include <cstring>

namespace espnow_base {

static const char *TAG = "espnow_base";

struct Message {
  uint8_t remote_id;
  uint8_t buttons;
  uint16_t battery_mv;
};

static volatile bool pending = false;
static volatile Message last_msg = {0, 0};

static void recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  ESP_LOGI(TAG, "Packet received, len=%d, src=%02X:%02X:%02X:%02X:%02X:%02X",
    len,
    info->src_addr[0], info->src_addr[1], info->src_addr[2],
    info->src_addr[3], info->src_addr[4], info->src_addr[5]);

  if (len >= 4) {
    last_msg.remote_id = data[0];
    last_msg.buttons = data[1];
    last_msg.battery_mv = data[2] | (data[3] << 8);
    pending = true;
    ESP_LOGI(TAG, "Remote ID=%d, buttons=%d, battery=%dmV", data[0], data[1], last_msg.battery_mv);
  } else {
    ESP_LOGW(TAG, "Packet too short: %d bytes", len);
  }
}

static void init() {
  esp_err_t err = esp_now_init();
  ESP_LOGI(TAG, "ESP-NOW init: %s", esp_err_to_name(err));

  err = esp_now_register_recv_cb(recv_cb);
  ESP_LOGI(TAG, "Register recv callback: %s", esp_err_to_name(err));

  // Log current WiFi channel
  uint8_t ch;
  wifi_second_chan_t sch;
  esp_wifi_get_channel(&ch, &sch);
  ESP_LOGI(TAG, "WiFi channel: %d", ch);
}

static bool consume(Message &msg) {
  if (!pending) return false;
  msg = {last_msg.remote_id, last_msg.buttons, last_msg.battery_mv};
  pending = false;
  return true;
}

}  // namespace espnow_base
