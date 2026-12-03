# eg4-vbms — Virtual BMS for an EG4 18kPV

An ESP32 that reads three mixed-brand LiFePO4 packs over RS485 and presents them to an EG4 18kPV inverter as **one
battery** over CAN (EG4/Pylon-style low-voltage frame set, Lithium Brand 0). Runs standalone; Home Assistant only displays.

| Pack | Link | Protocol |
|---|---|---|
| EG4 PowerPro WallMount AW 280Ah | RS485, DIP 64 | EG4 Modbus 0x40 (`eg4_bms`) |
| Humsienk 314Ah | RS485 | GROWATT-mode Modbus RTU, slave 1 |
| Humsienk 100Ah | RS485 | Pylontech 0x20, address 3 (`pace_bms`, locally patched) |

Inverter: 18kPV BAT/COM, CAN-H pin 4 / CAN-L pin 5, 500 kbit/s.

## Layout
- `firmware/esphome/` — snapshot of the live ESPHome config (the live copy is on the HA share, `/config/esphome`).
  - `18kpv-bms.yaml` — device config (XIAO ESP32-C6 today).
  - `packages/vbms-can-listen.yaml` — CAN bus, frame capture, TWAI diagnostics.
  - `packages/vbms-can-decode.yaml` — decoder for the EG4's own CAN frames (reference capture, listen use).
  - `packages/vbms-core.yaml` — aggregation core: bank CVL / CCL / DCL / DVL / SOC / flags, every 1 s.
  - `packages/vbms-can-tx.yaml` — sends 0x351 0x355 0x356 0x359 0x35C 0x35E to the inverter.
  - `components/` — local `uart_mux` (one UART shared by the packs) and patched `pace_bms`.
  - `common/` — shared base packages; secrets come from `secrets.yaml` (not in the repo, see `secrets.yaml.example`).
- `hardware/vbms-board/` — KiCad project for a dedicated board. **Starting point: a copy of the Sattelite
  (ESP32-C3FH4) board** from `tracker-esp32c6/hardware/Sattelite` as of 2026-12-02. Not yet modified.
- `hardware/libs/` — git submodule: `wdawson61/kicad_lib2` (shared KiCad symbols, footprints, 3D models), pinned at
  the same commit tracker-esp32c6 uses (2076ef3). Clone with `git clone --recurse-submodules`, or run
  `git submodule update --init` after a plain clone.
- `docs/` — status notes and HA dashboard card.

## Status (2026-12-02)
Live since 2026-11-26. See `docs/vbms-status-2026-11-26.md` and the header comments of each package for the change history.
