# Virtual BMS — status 2026-11-26 (LIVE)
(Replaces the lost ~/Downloads/vbms-handoff notes. Live configs: /Volumes/config/esphome.)

## State
- 18kPV: Battery Type 2 Lithium, Lithium Brand 0 (EG4), Batt Charge/Discharge Control = Volt. Grid-tied.
- ESP (XIAO ESP32-C6, 18kpv-bms) is the inverter's only BMS over CAN (BAT/COM pins 4/5, 500 kbit/s, Waveshare SN65HVD230,
  board 120 ohm fitted + inverter end). EG4 back on RS485 at DIP 64.
- Verified 2026-11-26: inverter shows BMS Limit Charge/Discharge 200/200 A, Charge/Discharge Allowed, Force Charge OFF,
  SOC = VBMS SOC (41 %); setting Inverter Max Chg to 50 A cut the charge to 50 A (~2 min as seen on the EG4 cloud page).

## Config (md5)
- 18kpv-bms.yaml de5fe4d0… (power_save_mode none; packages: vbms-can-listen v4 4e0cff47…, vbms-can-decode v2 fe51fd4b…,
  vbms-shadow v1.4 a8b66ec2…, vbms-can-tx v1 0e10e4f3…). Older versions in esphome/archive/.

## Rules in force (vbms-shadow v1.4)
CVL min(EG4 56.0, 314Ah reg 0x21, 16 x 3.50) = 56.0 V; DVL 46.4 V. CCL/DCL = min(200 A, pack limit / learned share);
EG4 200/200 A (its own CAN), 314Ah reg 0x19 184.5 A (meaning unconfirmed), 100Ah 100 A (placeholder).
Charge taper 3.45->3.55 V max cell (floor 10 A); discharge taper 3.05->2.90 V min cell. Temp: CCL 0 <0 or >50 C, DCL 0 >55 C.
Pack protection -> 0/0. Stale pack: ramp 30->60 s, then 0/0 + alarm. Rate up 10 A/s. Shares learned at steady |I|>20 A.
Learned 2026-11-26: charge EG4 49 / 314Ah 36 / 100Ah 15 %; discharge ~53-57 / 35 / 17 % (EG4 carries most).

## Watch / to do
- PROVING: "VBMS Transmit" switch is OFF after every ESP reboot -> inverter drops the battery until switched on.
  After a few days: restore_mode RESTORE_DEFAULT_ON in packages/vbms-can-tx.yaml.
- First full charge (taper), deep-ish discharge (DCL taper), Uptime/Reset Reason (Nov 20 Wi-Fi PHY crash -> power_save none).
- Standalone test (HA / Wi-Fi off). OTA rule: no ESP updates while the grid is down.
- Open: 100Ah real limits (manual), 314Ah reg 0x19 meaning, pace_bms "variant EG4" warnings, unknown frame bytes sent as 0.
- Next project: dedicated PCB.
