# vbms-board

Copied unchanged from the Sattelite board (tracker-esp32c6, hardware/Sattelite, 2026-12-02) and renamed. Libraries come
from the `hardware/libs` submodule (kicad_lib2), as in the tracker repo. Six 3D model paths that were absolute
(/Users/wdawson/mydev/tracker2/hardware/libs/3d/...) now use `${KIPRJMOD}/../libs/3d/`.

## Planned changes for the VBMS (to be designed)
- Keep: ESP32-C3FH4, USB/programming, THVD1426 auto-direction RS485 on UART1 (GPIO20/21, EN GPIO10, bias GPIO3).
- Remove: LSM6DSO IMU, wind-pulse input, battery divider, LoRa sheet (if unused).
- Add CAN: 3.3 V transceiver (SN65HVD230 class) on freed GPIOs (e.g. GPIO4 TX / GPIO5 RX — NOT the strapping
  pins GPIO2/GPIO8: bus-dominant at reset could mis-strap; TX needs a pull-up so the bus stays recessive through boot),
  120 ohm terminator on a solder jumper, common-mode choke, TVS.
- Add power: inverter +12V/GND terminal (500 mA max) -> reverse protection -> buck -> 3.3 V (and 5 V if needed).
  Do not use the inverter's -12V terminal.
- Connectors: RJ45 for the pack RS485 bus (1/8 B, 2/7 A, GND 3/6) and RJ45 for the inverter (CAN on 4/5 only).
- Test points: CANH/CANL, RS485 A/B, 3V3, 12V.
