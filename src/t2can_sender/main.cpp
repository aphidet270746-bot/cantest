#include <Arduino.h>
#include <SPI.h>
#include <mcp2515.h>

// CAN-A on LilyGO T-2Can V1.0 (ESP32-S3, MCP2515 via SPI)
#define SPI_SCLK 12
#define SPI_MOSI 11
#define SPI_MISO 13
#define MCP2515_CS 10
#define MCP2515_RST 9
#define MCP2515_INT 8

#define RUNMODE_INTERVAL_MS 100

MCP2515 Can_A(MCP2515_CS, 10000000, &SPI);
struct can_frame Can_A_RxFrame;

// car run-mode: set 1-4 directly here (no switch wired yet)
int runMode = 1;

void setupCanA() {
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

  Serial.println("CAN-A (MCP2515) sender ready");
}

void readCanA() {
  uint8_t irq = Can_A.getInterrupts();

  if (irq & MCP2515::CANINTF_RX0IF) {
    if (Can_A.readMessage(MCP2515::RXB0, &Can_A_RxFrame) == MCP2515::ERROR_OK) {
      Serial.printf("RX id=0x%03X len=%d data:", Can_A_RxFrame.can_id, Can_A_RxFrame.can_dlc);
      for (int i = 0; i < Can_A_RxFrame.can_dlc; i++) Serial.printf(" %02X", Can_A_RxFrame.data[i]);
      Serial.println();
    }
  }
  if (irq & MCP2515::CANINTF_RX1IF) {
    if (Can_A.readMessage(MCP2515::RXB1, &Can_A_RxFrame) == MCP2515::ERROR_OK) {
      Serial.printf("RX id=0x%03X len=%d data:", Can_A_RxFrame.can_id, Can_A_RxFrame.can_dlc);
      for (int i = 0; i < Can_A_RxFrame.can_dlc; i++) Serial.printf(" %02X", Can_A_RxFrame.data[i]);
      Serial.println();
    }
  }
}

// car run-mode CAN frame: sends throttle amp + throttle current as SDO (id 0x601)
// same wire protocol as src/sender (node12), ported to CAN-A / MCP2515 hardware
void SendCAN_runMode(float throtamp, float throtcur) {
  int amp = (int)(throtamp * 32);
  int cur = (int)(throtcur * 32);

  struct can_frame frame;
  frame.can_dlc = 8;

  // Throtamp
  frame.can_id = 0x601;
  frame.data[0] = 0x40;
  frame.data[1] = 0x00;
  frame.data[2] = 0x20;
  frame.data[3] = 0x2F;              // list no = 47 for focV4.97R
  frame.data[4] = (uint8_t)(amp);      // LSB
  frame.data[5] = (uint8_t)(amp >> 8); // MSB
  frame.data[6] = 0x00;
  frame.data[7] = 0x00;
  Can_A.sendMessage(&frame);
  Serial.printf("runMode=%d TX id=0x601 throtamp=%.1f amp=%d data:", runMode, throtamp, amp);
  for (int i = 0; i < 8; i++) Serial.printf(" %02X", frame.data[i]);
  Serial.println();

  // Throtcur
  frame.can_id = 0x601;
  frame.data[0] = 0x40;
  frame.data[1] = 0x00;
  frame.data[2] = 0x20;
  frame.data[3] = 0x31;              // list no = 49
  frame.data[4] = (uint8_t)(cur);      // LSB
  frame.data[5] = 0x00;
  frame.data[6] = 0x00;
  frame.data[7] = 0x00;
  Can_A.sendMessage(&frame);
  Serial.printf("runMode=%d TX id=0x601 throtcur=%.1f cur=%d data:", runMode, throtcur, cur);
  for (int i = 0; i < 8; i++) Serial.printf(" %02X", frame.data[i]);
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

void setup() {
  Serial.begin(115200);
  delay(300);
  setupCanA();
}

void loop() {
  handleSerialInput();
  readCanA();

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
