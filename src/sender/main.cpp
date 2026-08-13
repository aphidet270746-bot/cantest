#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX_PIN GPIO_NUM_27
#define CAN_RX_PIN GPIO_NUM_26
#define CAN_SE_PIN 23   // standby pin, LOW = transceiver active

#ifndef TX_ID
#define TX_ID 0x100
#endif
#define SEND_INTERVAL_MS 1000
#define RUNMODE_INTERVAL_MS 100

// car run-mode: set 1-4 directly here (no switch wired yet)
int runMode = 1;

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
  Serial.println("CAN sender ready");
}

void sendMsg() {
  twai_message_t msg;
  msg.identifier = TX_ID;
  msg.extd = 0;
  msg.rtr = 0;
  msg.data_length_code = 8;
  static uint8_t counter = 0;
  for (int i = 0; i < 8; i++) msg.data[i] = i == 0 ? counter : i;
  counter++;

  if (twai_transmit(&msg, pdMS_TO_TICKS(1000)) == ESP_OK) {
    Serial.printf("TX id=0x%X cnt=%d\n", TX_ID, counter);
  } else {
    Serial.println("send fail");
  }
}

// car run-mode CAN frame: sends throttle amp + throttle current as SDO (id 0x601)
// ported from SendCAN_runMode() in RealDash_HallTech_USB_BT_Safari_v2_1.ino
void SendCAN_runMode(float throtamp, float throtcur) {
  int amp = (int)(throtamp * 32);
  int cur = (int)(throtcur * 32);

  twai_message_t message;
  message.extd = 0;
  message.rtr = 0;
  message.data_length_code = 8;

  // Throtamp
  message.identifier = 0x601;
  message.data[0] = 0x40;
  message.data[1] = 0x00;
  message.data[2] = 0x20;
  message.data[3] = 0x2F;              // list no = 47 for focV4.97R
  message.data[4] = (uint8_t)(amp);      // LSB
  message.data[5] = (uint8_t)(amp >> 8); // MSB
  message.data[6] = 0x00;
  message.data[7] = 0x00;
  twai_transmit(&message, pdMS_TO_TICKS(100));
  Serial.printf("runMode=%d TX id=0x601 throtamp=%.1f amp=%d data:", runMode, throtamp, amp);
  for (int i = 0; i < 8; i++) Serial.printf(" %02X", message.data[i]);
  Serial.println();

  // Throtcur
  message.identifier = 0x601;
  message.data[0] = 0x40;
  message.data[1] = 0x00;
  message.data[2] = 0x20;
  message.data[3] = 0x31;              // list no = 49
  message.data[4] = (uint8_t)(cur);      // LSB
  message.data[5] = 0x00;
  message.data[6] = 0x00;
  message.data[7] = 0x00;
  twai_transmit(&message, pdMS_TO_TICKS(100));
  Serial.printf("runMode=%d TX id=0x601 throtcur=%.1f cur=%d data:", runMode, throtcur, cur);
  for (int i = 0; i < 8; i++) Serial.printf(" %02X", message.data[i]);
  Serial.println();
}

// read runMode from serial: type 1-4 + Enter in the monitor to switch live
void handleSerialInput() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '1' && c <= '4') {
      runMode = c - '0';
      Serial.printf("runMode set to %d\n", runMode);
    }
  }
}

void loop() {
  handleSerialInput();

  static unsigned long last = 0;
  if (millis() - last > SEND_INTERVAL_MS) {
    last = millis();
    sendMsg();
  }

  static unsigned long lastMode = 0;
  if (runMode != 0 && millis() - lastMode > RUNMODE_INTERVAL_MS) {
    lastMode = millis();
    switch (runMode) {
      case 1: SendCAN_runMode(10, 4.0); break;
      case 2: SendCAN_runMode(10, 3.5); break;
      case 3: SendCAN_runMode(10, 2.5); break;
      case 4: SendCAN_runMode(10, 2.0); break;
    }
  }
}
