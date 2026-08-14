#include <Arduino.h>
#include <SPI.h>
#include <mcp2515.h>

// CAN-A on LilyGO T-2Can V1.0 (MCP2515 via SPI) — combined sender + receiver
#define SPI_SCLK 12
#define SPI_MOSI 11
#define SPI_MISO 13
#define MCP2515_CS 10
#define MCP2515_RST 9
#define MCP2515_INT 8

#define SEND_INTERVAL_MS 200

MCP2515 Can_A(MCP2515_CS, 10000000, &SPI);
struct can_frame rxFrame;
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

  Serial.println("CAN-A sender+receiver ready (500kbps, MCP2515)");
}

void loop() {
  // --- receive ---
  uint8_t irq = Can_A.getInterrupts();

  if (irq & MCP2515::CANINTF_RX0IF) {
    if (Can_A.readMessage(MCP2515::RXB0, &rxFrame) == MCP2515::ERROR_OK) {
      Serial.printf("can a rx (RXB0): ID=0x%03X LEN=%d DATA=", rxFrame.can_id, rxFrame.can_dlc);
      for (int i = 0; i < rxFrame.can_dlc; i++) Serial.printf("%02X ", rxFrame.data[i]);
      Serial.println();
    }
  }
  if (irq & MCP2515::CANINTF_RX1IF) {
    if (Can_A.readMessage(MCP2515::RXB1, &rxFrame) == MCP2515::ERROR_OK) {
      Serial.printf("can a rx (RXB1): ID=0x%03X LEN=%d DATA=", rxFrame.can_id, rxFrame.can_dlc);
      for (int i = 0; i < rxFrame.can_dlc; i++) Serial.printf("%02X ", rxFrame.data[i]);
      Serial.println();
    }
  }

  // --- send ---
  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();

    struct can_frame txFrame;
    txFrame.can_id = 0x123;
    txFrame.can_dlc = 8;
    txFrame.data[0] = counter;
    for (int i = 1; i < 8; i++) txFrame.data[i] = i;

    uint8_t result = Can_A.sendMessage(&txFrame);
    if (result == MCP2515::ERROR_OK) {
      Serial.printf("can a tx: ID=0x%03X DATA=", txFrame.can_id);
      for (int i = 0; i < txFrame.can_dlc; i++) Serial.printf("%02X ", txFrame.data[i]);
      Serial.println();
    } else {
      Serial.printf("can a tx fail (err=%d)\n", result);
    }

    counter++;
  }
}
