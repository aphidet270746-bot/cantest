#include <Arduino.h>
#include "driver/twai.h"

// CAN-B on LilyGO T-2Can V1.0 (native ESP32-S3 TWAI)
#define CAN_TX_PIN GPIO_NUM_7
#define CAN_RX_PIN GPIO_NUM_6

#define SEND_INTERVAL_MS 1000

uint8_t counter = 0;
unsigned long lastSend = 0;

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
  Serial.println("CAN-B sender ready (500kbps, native TWAI)");
}

void loop() {
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();

    twai_message_t msg;
    msg.identifier = 0x123;
    msg.extd = 0;
    msg.rtr = 0;
    msg.data_length_code = 8;
    msg.data[0] = counter;
    for (int i = 1; i < 8; i++) msg.data[i] = i;

    if (twai_transmit(&msg, pdMS_TO_TICKS(1000)) == ESP_OK) {
      Serial.printf("can b tx: ID=0x%03X DATA=", msg.identifier);
      for (int i = 0; i < msg.data_length_code; i++) Serial.printf("%02X ", msg.data[i]);
      Serial.println();
    } else {
      Serial.println("can b tx fail");
    }

    counter++;
  }
}
