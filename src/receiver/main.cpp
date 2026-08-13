#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX_PIN GPIO_NUM_27
#define CAN_RX_PIN GPIO_NUM_26
#define CAN_SE_PIN 23   // standby pin, LOW = transceiver active

void setup() {
  Serial.begin(115200);

  pinMode(CAN_SE_PIN, OUTPUT);
  digitalWrite(CAN_SE_PIN, LOW);   // wake transceiver

  twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
    Serial.println("driver install fail");
    return;
  }
  if (twai_start() != ESP_OK) {
    Serial.println("twai start fail");
    return;
  }
  Serial.println("CAN receiver ready");
}

// decode runMode SDO frame (id 0x601) sent by SendCAN_runMode() on the sender
void decodeRunMode(const twai_message_t &rx) {
  if (rx.data[3] == 0x2F) {                       // list no 47 = throtamp
    int amp = rx.data[4] | (rx.data[5] << 8);
    Serial.printf("DECODE runMode throtamp=%.2f (amp=%d)\n", amp / 32.0, amp);
  } else if (rx.data[3] == 0x31) {                 // list no 49 = throtcur
    int cur = rx.data[4] | (rx.data[5] << 8);
    Serial.printf("DECODE runMode throtcur=%.2f (cur=%d)\n", cur / 32.0, cur);
  }
}

void loop() {
  twai_message_t rx;
  if (twai_receive(&rx, portMAX_DELAY) == ESP_OK) {
    Serial.printf("RX id=0x%X len=%d data:", rx.identifier, rx.data_length_code);
    for (int i = 0; i < rx.data_length_code; i++) Serial.printf(" %02X", rx.data[i]);
    Serial.println();

    if (rx.identifier == 0x601 && rx.data_length_code == 8) {
      decodeRunMode(rx);
    }
  }
}
