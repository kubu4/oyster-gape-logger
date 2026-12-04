# Breadboard / Perma-Proto build guide

This guide builds the logger from section 4 of the [README](../README.md) on **Adafruit half-size boards**, so no custom PCB is needed.

- **Board A**: Feather, RTC, sensor power switch, ADS1115 #1, ports 1–4. It's a complete working logger on its own.
- **Board B**: ADS1115 #2 and #3, ports 5–12. It connects to Board A with 6 wires.

Build and test on a **solderless half-size breadboard** first. For deployment, rebuild on **Perma-Proto half-size boards** (Adafruit #571, 3-pack). They have the same holes, rows and rails, so this layout transfers hole-for-hole and can be soldered. Solderless breadboards aren't reliable enough for deployment: contacts loosen and corrode.

The firmware needs no changes. With only Board A built, ports 5–12 are logged as `NA`, and `events.txt` notes that ADS1115 0x49 and 0x4A are missing.

---

## Breadboard orientation and naming

```
   LEFT RAILS     LEFT HALF            RIGHT HALF        RIGHT RAILS
   L−    L+     a  b  c  d  e   ║   f  g  h  i  j       R+    R−
                (one strip)     ║   (one strip)
```

- **Rows 1–30** run top to bottom. In each row, holes **a–e** are connected to each other, and so are **f–j**. The two halves are separated by the center channel `║`.
- **Rails** run the full length of the board. Use the board's printed **red (+)** and **blue (−)** markings. The left/right order in these drawings may not match your board.
- Hole names are column+row, e.g. **`b17`** = column b, row 17.
- **Rail functions in this build:**
  - **L+** = 3V3 (always on, from the Feather)
  - **L−** = GND
  - **R+** = **3V3_SW**, the switched sensor power. Never connect it directly to 3V3.
  - **R−** = GND

> **Check labels, not just row numbers.** The pin rows below match the standard Feather M0 Adalogger, ADS1115 (#1085) and DS3231 pinouts. Check them against the labels printed on your boards. If a label differs, follow the label.

---

## Before you start

- Solder the supplied header pins to the Feather, ADS1115 boards and DS3231. The pins should point **down**, with the parts on top.
- **Sensor power switch:** solder the DMG3415U P-FET (or AO3401A; same pinout) onto a SOT-23 adapter (SparkFun BOB-00717) with a 3-pin header. The adapter's header order may not match the SOT-23 pin order, so check the silkscreen and label each header pin G/S/D before wiring. For both parts, pin 1 = **G**ate, 2 = **S**ource, 3 = **D**rain.
  - *Shortcut for first tests:* skip the P-FET and jumper **L+ → R+** so the sensors are always on. Remove that jumper when you add the P-FET.
- **Sensor leads:** stranded wire doesn't stay in breadboard holes. Tin the stripped ends with solder, or crimp on male pins. For first tests, a bare DRV5055 on three jumper wires works fine.

---

## Board A: layout

```
             L−  L+    a  b  c  d  e  ║  f  g  h  i  j    R+  R−
 row  1      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  ▒  ·  ·    ·   ·    F: RST   (USB end hangs off the top)
 row  2      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  ▒  ·  ·    ·   ·    F: 3V
 row  3      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  ▒  ·  ·    ·   ·    F: AREF
 row  4      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  ▒  ·  ·    ·   ·    F: GND
 row  5      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A0          | F: BAT
 row  6      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A1          | F: EN
 row  7      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A2          | F: USB
 row  8      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A3          | F: 13
 row  9      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A4          | F: 12  (sensor power control)
 row 10      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: A5          | F: 11  (RTC wake)
 row 11      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: SCK         | F: 10
 row 12      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: MOSI        | F: 9   (= VBAT sense, don't use)
 row 13      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: MISO        | F: 6
 row 14      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: RX          | F: 5
 row 15      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: TX          | F: SCL
 row 16      ·   ·     ·  F  ▒  ▒  ▒  ║  ▒  ▒  F  ·  ·    ·   ·    F: (unused)    | F: SDA
 row 17      ·   ·     ·  ·  Q  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    Q: P-FET Gate  | R: DS3231 pin
 row 18      ·   ·     ·  ·  Q  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    Q: P-FET Source| R: DS3231 pin
 row 19      ·   ·     ·  ·  Q  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    Q: P-FET Drain | R: DS3231 pin
 row 20      ·   ·     ·  ·  ·  ·  ·  ║  ·  ·  ·  ·  R    ×   ×                   | R: DS3231 pin
 row 21      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    A: VDD         | R: DS3231 pin
 row 22      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    A: GND         | R: DS3231 pin
 row 23      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    A: SCL         | R: DS3231 pin
 row 24      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  R    ×   ×    A: SDA         | R: DS3231 pin
 row 25      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: ADDR
 row 26      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: ALRT (unused)
 row 27      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: A0  ──► PORT 1
 row 28      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: A1  ──► PORT 2
 row 29      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: A2  ──► PORT 3
 row 30      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    A: A3  ──► PORT 4

 F = Feather M0 Adalogger pin (16-pin header in column b, 12-pin header in column h)
 ▒ = under the Feather (no access)
 Q = P-FET on SOT-23 adapter (column c)
 A = ADS1115 #1 header pin (column a; board body hangs off the LEFT edge, over the left rails)
 R = DS3231 header pin (column j; board body hangs off the RIGHT edge, over the right rails).
     Rows 17–24 are shown, but how many pins it has and their order depend on the board version; wire it by its printed labels.
 × = rail holes hidden under an overhanging board. Use rail holes in other rows.
 · = free hole
```

### Board A: wiring list

Do these in order and tick them off. "Rail" means any free hole on that rail.

**Power**
| # | From | To | Purpose |
|---|---|---|---|
| A1 | `a2` (Feather 3V) | L+ rail | 3V3 supply rail |
| A2 | `a4` (Feather GND) | L− rail | Ground rail |
| A3 | `b21` (ADS VDD) | L+ rail (around row 19–20) | ADS1115 #1 power |
| A4 | `b22` (ADS GND) | L− rail (around row 19–20) | ADS1115 #1 ground |
| A5 | `e22` (GND row) | R− rail (rows 1–16) | Grounds the right-hand rail |

**Sensor power switch (P-FET)**
| # | From | To | Purpose |
|---|---|---|---|
| A6 | **10 kΩ** resistor: `a17` (Gate) | L+ rail | Keeps sensors OFF by default |
| A7 | `b17` (Gate) | `i9` (Feather D12) | Firmware switches sensors on/off |
| A8 | `a18` (Source) | L+ rail | 3V3 into the switch |
| A9 | `a19` (Drain) | R+ rail (rows 1–16) | Switched output, making **R+ = 3V3_SW** |
| A10 | **10 µF** capacitor | R+ rail to R− rail (rows 1–16) | Steadies sensor supply. On an electrolytic, the striped (−) leg goes to R−. |

**ADS1115 #1 (I2C address 0x48)**
| # | From | To | Purpose |
|---|---|---|---|
| A11 | `c25` (ADDR) | `c22` (GND row) | Sets address 0x48 |
| A12 | `b23` (ADS SCL) | `i15` (Feather SCL) | I2C clock |
| A13 | `b24` (ADS SDA) | `i16` (Feather SDA) | I2C data |

**DS3231 RTC.** Find each pin's row by its printed label, then use hole **f** in that row.
| # | From | To | Purpose |
|---|---|---|---|
| A14 | DS3231 **VIN** row | `c21` (3V3) | RTC power, always on. **Not** R+. |
| A15 | DS3231 **GND** row | `d22` | RTC ground |
| A16 | DS3231 **SCL** row | `j15` | I2C clock |
| A17 | DS3231 **SDA** row | `j16` | I2C data |
| A18 | DS3231 **SQW** (or INT/SQW) row | `i10` (Feather D11) | Wakes the logger for each sample |
| n/a | DS3231 32K, BAT, RST | not connected | |

**Ports 1–4.** Repeat for each row: `n` = 27 (port 1), 28 (port 2), 29 (port 3), 30 (port 4).
| Part | From | To | Purpose |
|---|---|---|---|
| **1 kΩ** resistor | `e<n>` | `f<n>` (across the center channel) | Joins sensor to ADC input; protects the ADC |
| **100 kΩ** resistor | `j<n>` | R− rail (rows 25–30) | Unplugged port reads ≈0 V and is logged as `NA` |
| Sensor **OUT** (white) | `g<n>` | | Sensor signal |
| Sensor **VCC** (red) | R+ rail | | Switched sensor power |
| Sensor **GND** (black) + shield/drain | R− rail | | Ground |

**On/off (optional for bench testing)**
| # | From | To | Purpose |
|---|---|---|---|
| A19 | Reed switch | `j6` (Feather EN) to R− rail | Magnet near switch = logger OFF. Leave it out on the bench so the logger is always on. |

> The 10 nF filter capacitors from section 4 of the README are **left off** here, because there aren't enough free rail holes. The ADS1115's internal filtering is usually enough. If a sensor's reading jitters by more than about 2 mV with the magnet held still, add a 10 nF capacitor from `g<n>` to the R− rail. On a Perma-Proto you can share a rail hole with another lead.

---

## Board B: layout (ports 5–12, second half-size board)

```
             L−  L+    a  b  c  d  e  ║  f  g  h  i  j    R+  R−
 row  1      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: VDD
 row  2      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: GND
 row  3      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: SCL
 row  4      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: SDA
 row  5      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: ADDR
 row  6      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: ALRT (unused)
 row  7      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: A0 ──► PORT 5
 row  8      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: A1 ──► PORT 6
 row  9      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: A2 ──► PORT 7
 row 10      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #2: A3 ──► PORT 8
 row 11      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: VDD
 row 12      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: GND
 row 13      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: SCL
 row 14      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: SDA
 row 15      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: ADDR
 row 16      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: ALRT (unused)
 row 17      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: A0 ──► PORT 9
 row 18      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: A1 ──► PORT 10
 row 19      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: A2 ──► PORT 11
 row 20      ×   ×     A  ·  ·  ·  ·  ║  ·  ·  ·  ·  ·    ·   ·    ADS #3: A3 ──► PORT 12
 rows 21–30  free (left rails usable here)

 Both ADS1115 boards: header in column a, bodies hang off the LEFT edge.
 Board B's left rails are not used.
```

### Board B: wiring list
| # | From | To | Purpose |
|---|---|---|---|
| B1 | `c1` | `c11` | VDD to VDD |
| B2 | `c2` | `c12` | GND to GND |
| B3 | `c3` | `c13` | SCL to SCL |
| B4 | `c4` | `c14` | SDA to SDA |
| B5 | `d5` (ADS #2 ADDR) | `d1` (VDD) | Sets address **0x49** |
| B6 | `d15` (ADS #3 ADDR) | `d14` (SDA) | Sets address **0x4A** |

**Wires between Board A and Board B** (keep them under about 30 cm; twist SCL with GND and SDA with GND if they're long)
| # | Board A | Board B | Signal |
|---|---|---|---|
| W1 | `d21` | `b11` | 3V3 (always on) |
| W2 | R− rail | `b12` | GND |
| W3 | `c23` | `b13` | SCL |
| W4 | `c24` | `b14` | SDA |
| W5 | R+ rail | R+ rail | 3V3_SW (switched sensor power) |
| W6 | R− rail | R− rail | GND |

**Ports 5–12.** Same pattern as Board A: rows `n` = 7, 8, 9, 10 → ports 5–8, and rows 17, 18, 19, 20 → ports 9–12.
- **1 kΩ** from `e<n>` to `f<n>`
- **100 kΩ** from `j<n>` to the R− rail
- Sensor OUT → `g<n>`, VCC → R+ rail, GND + shield → R− rail

---

## Bring-up and testing (in order)

1. **Feather only.** Plug in USB and upload the Arduino *Blink* example to confirm the board and IDE work.
2. **Add the DS3231 (A1–A2, A14–A18).** Copy `firmware/gape_logger/config.txt` to the microSD card and set `debug=1`. Upload `gape_logger.ino` and open the Serial Monitor at 115200 baud. Send `T<YYYY-MM-DDTHH:MM:SS>` in UTC to set the clock. You should see one line per second with all ports `NA`. If the LED blinks 3× repeatedly, the RTC wasn't found; 2× means the SD card wasn't found.
3. **Add ADS1115 #1 and the P-FET (A3–A13).** Use the L+→R+ jumper shortcut until the P-FET is in place. Plug in one sensor on port 1:
   - With no magnet nearby, port 1 should read about **1650 mV**.
   - Moving a magnet toward the sensor should push the reading up or down depending on which pole faces it.
   - Ports with no sensor should read `NA`.
4. **Add ports 2–4,** then check each port responds to the magnet and that the readings land in the matching `p0X_mV` column.
5. **Build Board B and connect W1–W6.** Reboot. `events.txt` should no longer list ADS1115 0x49/0x4A as missing. Test ports 5–12 the same way.
6. **Low-power check.** Set `debug=0`, power from the battery, and measure the current (README section 10). The USB serial connection drops while the board sleeps; that's normal.

---

## Moving to the soldered build (deployment)

1. Rebuild **Board A** and **Board B** on two **Perma-Proto half-size** boards (#571), using the same holes. Solder each part, and use solid-core 22 AWG hookup wire for the jumpers.
2. Solder the **bulkhead connector pigtails** (from the SP13 sockets on the end cap) straight into the port holes: OUT → `g<n>`, VCC → R+, GND/shield → R−. The SP13 connectors already make the sensors detachable, so the internal JST-XH connectors are optional.
3. Clean off flux with isopropyl alcohol. Re-run the bench tests, then mount both boards on standoffs on the internal sled. Each board with its overhanging ADS1115/DS3231 boards is about 90 mm wide, which fits the about 102 mm inside diameter of the 4" PVC housing.
4. Label the inside end of each pigtail with its port number (P01–P12), matching the outside of the end cap.
