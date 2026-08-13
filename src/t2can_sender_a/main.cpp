#include <Arduino.h>
#include <SPI.h>
#include <mcp2515.h>

// CAN-A on LilyGO T-2Can V1.0 (MCP2515 via SPI)
#define SPI_SCLK 12
#define SPI_MOSI 11
#define SPI_MISO 13
#define MCP2515_CS 10
#define MCP2515_RST 9
#define MCP2515_INT 8

#define SEND_INTERVAL_MS 1000

MCP2515 Can_A(MCP2515_CS, 10000000, &SPI);
uint8_t counter = 0;
unsigned long lastSend = 0;

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(MCP2515_RST, OUTPUT);
  digitalWrite(MCP2515_RST, HIGH);
  delay(100);
  digitalWrite(MCP2515_RST, LOW);
  delay(100);
  digitalWrite(MCP2515_RST, HIGH);
  delay(100);

  SPI.begin(SPI_SCLK, SPI_MISO, SPI_MOSI, MCP2515_CS);

  Can_A.reset();
  Can_A.setBitrate(CAN_500KBPS);
  Can_A.setNormalMode();

  Serial.println("CAN-A sender ready (500kbps, MCP2515)");
}

void loop() {
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();

    struct can_frame frame;
    frame.can_id = 0x123;
    frame.can_dlc = 8;
    frame.data[0] = counter;
    for (int i = 1; i < 8; i++) frame.data[i] = i;

    uint8_t result = Can_A.sendMessage(&frame);
    if (result == MCP2515::ERROR_OK) {
      Serial.printf("can a tx: ID=0x%03X DATA=", frame.can_id);
      for (int i = 0; i < frame.can_dlc; i++) Serial.printf("%02X ", frame.data[i]);
      Serial.println();
    } else {
      Serial.printf("can a tx fail (err=%d)\n", result);
    }

    counter++;
  }
}
