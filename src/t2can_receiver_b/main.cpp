#include <Arduino.h>
#include "driver/twai.h"

// CAN-B on LilyGO T-2Can V1.0 (native ESP32-S3 TWAI)
#define CAN_TX_PIN GPIO_NUM_7
#define CAN_RX_PIN GPIO_NUM_6

void setup() {
  Serial.begin(115200);
  delay(300);

  twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
    Serial.println("can b: driver install fail");
    return;
  }
  if (twai_start() != ESP_OK) {
    Serial.println("can b: start fail");
    return;
  }
  Serial.println("CAN-B receiver ready (500kbps, native TWAI)");
}

void loop() {
  twai_message_t rx;
  if (twai_receive(&rx, portMAX_DELAY) == ESP_OK) {
    Serial.printf("can b rx: ID=0x%03X LEN=%d DATA=", rx.identifier, rx.data_length_code);
    for (int i = 0; i < rx.data_length_code; i++) Serial.printf("%02X ", rx.data[i]);
    Serial.println();
  }
}
