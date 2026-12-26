# Display adapter for the Battery Aggregate Monitor

Rev A schematic, 2026-12-25. Display: Newhaven NHD-2.4-240320AF-CSXP-CTP (2.4", 320 x 240, landscape).

## Cable, J1 on the adapter to J20 on the main board (JST SH, SM12B-SRSS-TB, 12 pins)

| Pin | Signal | ESP32-S3 |
|---|---|---|
| 1 | 5V (main board U2 input, about 4.6 V) | - |
| 2 | GND | - |
| 3 | SCK (33 ohm at the S3) | GPIO33 |
| 4 | GND | - |
| 5 | MOSI | GPIO34 |
| 6 | D/C | GPIO35 |
| 7 | CS | GPIO36 |
| 8 | Reset, display and touch | GPIO37 |
| 9 | Backlight PWM | GPIO38 |
| 10 | Touch SDA | GPIO39 |
| 11 | Touch SCL | GPIO40 |
| 12 | Touch INT | GPIO41 |

The cable must be wired pin 1 to pin 1. Keep it under about 100 mm. Only 5 V crosses the cable; 3.3 V is made on the adapter.

## Parts (LCSC numbers looked up 2026-12-25; check live stock before ordering)

| Ref | Part | LCSC | JLCPCB type | Why |
|---|---|---|---|---|
| J1, and J20 on the main board | JST SM12B-SRSS-TB(LF)(SN) | C160411 | - | Cable |
| J2 | Hirose FH12-40S-0.5SH(55) | C202114 | - | Display tail |
| J3 | Molex 522710679 (52271-0679) | C293742 | - | Touch tail |
| U1 | AP2112K-3.3TRG1 | C51118 | Extended | 3.3 V for the display and touch, 38 mA max |
| Q1 | AO3400A | C20917 | Basic | Switches the backlight, about 80 mA |
| R1 | 20 ohm 1206, 1206W4F200JT5E | C17955 | Basic | Sets the backlight current |
| R2 | 100k 0402, 0402WGF1003TCE | C25741 | Basic | Keeps the backlight off while the S3 boots |
| R3, R4 | 4.7k 0402, 0402WGF4701TCE | C25900 | Basic | I2C pull-ups for touch, required by Newhaven |
| C1, C4 | 10 uF 25 V 0805, CL21A106KAYNNNE | C15850 | Basic | Regulator input and output |
| C2, C3 | 100 nF 16 V 0402, CL05B104KO5NNNC | C1525 | Basic | Decoupling at the display and touch connectors |
| R60, main board | 33 ohm 0402, 0402WGF330JTCE | C25105 | Basic | Damps the SPI clock into the cable |

Touch INT uses the ESP32-S3's internal pull-up.

## Mechanical (approximate, check with a sample)

- Stack, front to back: panel, gasket, display (4.13 +/- 0.3 mm), tape, 3 mm spacer, tape, 1.6 mm adapter board. All parts on the rear face.
- Board about 82 x 48 mm, M2.5 hole in each corner, slot about 6.5 x 41 mm at the tail edge.
- Both tails go through the slot to bottom-contact connectors on the rear.
- Bend radius about 4 mm with a 3 mm spacer. The bend uses about 12.6 mm of the 30 mm display tail, so the J2 opening sits about 13 mm from the slot.
- Case 58 mm tall. Panel about 229 mm long.

## Open

- J3 (Molex 52271-0679) has no footprint assigned: add it from the Molex drawing.
- J2: confirm the FH12-40S footprint against the part ordered, and that pad 1 meets tail pin 1 once the tail is folded.
- Ask Newhaven where the display tail may be bent. Its small parts, about 3 to 13 mm from the glass, fall inside the bend.
- ERC has not been run. The nets were checked from a KiCad 7 netlist.
