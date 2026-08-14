# cantest

CAN bus test/simulator project. Two board families:

- **node12 / node13** — plain ESP32 dev boards (`esp32dev`), native TWAI, GPIO27=TX / GPIO26=RX, GPIO23=transceiver standby (SN65HVD230-style breakout).
- **t2can_\*** — LilyGO T-2Can V1.0 (ESP32-S3). Two CAN interfaces on one board:
  - **CAN-A**: MCP2515 add-on via SPI (CS=10, RST=9, INT=8, SCLK=12, MOSI=11, MISO=13).
  - **CAN-B**: native ESP32-S3 TWAI (TX=GPIO7, RX=GPIO6).

All environments run CAN at **500 kbps**.

## Setup

```
pio run -e <env_name>              # build
pio run -e <env_name> -t upload    # build + flash
pio device monitor -p <COM> -b 115200
```

Requires PlatformIO CLI (`~/.platformio/penv/Scripts/pio.exe` if not on PATH).

Each env has `upload_port`/`monitor_port` hardcoded — edit `platformio.ini` if your board enumerates on a different COM port.

## Environments

| env | board | port | src | what it does |
|---|---|---|---|---|
| `node12` | esp32dev | COM12 | `src/sender` | RealDash-style runMode simulator. Sends SDO frame id `0x601` (throtamp/throtcur) every 100ms via native TWAI. Type `1`-`4` in Serial Monitor to switch mode live. |
| `node13` | esp32dev | COM13 | `src/receiver` | Receives on native TWAI, prints every frame, decodes `0x601` SDO (throtamp/throtcur). |
| `t2can_com10` | esp32-s3-devkitc-1 | COM10 | `src/t2can_sender` | Same runMode simulator as node12, but sends via T-2Can **CAN-A** (MCP2515). Also reads CAN-A in the background. |
| `t2can_a` | esp32-s3-devkitc-1 | COM10 | `src/t2can_a` | Combined test: sends id `0x123` counter frame every 200ms **and** prints every frame received, both via **CAN-A** (MCP2515). |
| `t2can_sender_a` | esp32-s3-devkitc-1 | COM10 | `src/t2can_sender_a` | Minimal test: sends id `0x123` counter frame every 1s via **CAN-A** (MCP2515). |
| `t2can_sender_b` | esp32-s3-devkitc-1 | COM10 | `src/t2can_sender_b` | Minimal test: sends id `0x123` counter frame every 1s via **CAN-B** (native TWAI). |
| `t2can_receiver_a` | esp32-s3-devkitc-1 | COM10 | `src/t2can_receiver_a` | Prints every frame received on **CAN-A** (MCP2515). |
| `t2can_receiver_b` | esp32-s3-devkitc-1 | COM10 | `src/t2can_receiver_b` | Prints every frame received on **CAN-B** (native TWAI). |

## Typical test pairs

- **node12 (sender) ↔ node13 (receiver)**: two esp32dev boards, native TWAI both sides.
  ```
  pio run -e node13 -t upload   # flash receiver first
  pio run -e node12 -t upload   # flash sender
  pio device monitor -p COM13 -b 115200
  ```

- **T-2Can CAN-A ↔ node13 (or t2can_receiver_b on a second T-2Can)**: wire CANH-CANH, CANL-CANL, GND-GND, terminate 120Ω both ends.
  ```
  pio run -e t2can_com10 -t upload
  pio device monitor -p COM13 -b 115200
  ```

- **T-2Can CAN-A ↔ CAN-B loop test on the same board** (needs external jumper CANH/CANL between the CAN-A add-on transceiver and CAN-B onboard transceiver): flash `t2can_sender_a` or `t2can_receiver_a` and `t2can_sender_b`/`t2can_receiver_b` — but note **only one env can occupy COM10 at a time**, so this pair needs two separate T-2Can boards, one per side.

## Gotchas

- **T-2Can boards need `ARDUINO_USB_CDC_ON_BOOT=1`** (already set in every `t2can_*` env) or `Serial` output goes to physical UART0 pins instead of the USB port you're monitoring — you'll upload fine but see nothing in the monitor.
- If upload fails with `Could not open COMx, the port is busy`: a stray `pio device monitor` process is still holding the port. Kill it (Task Manager → `platformio.exe`/`python.exe`, or `Stop-Process`) before retrying.
- `mcp2515` lib pulled from `https://github.com/autowp/arduino-mcp2515.git` — only needed on envs touching CAN-A.
