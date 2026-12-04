# Oyster Gape Logger

A 12-channel oyster valve-gape logger built on linear Hall effect sensors. Each oyster carries a small epoxy-potted Hall sensor on one valve and a neodymium magnet on the other. Each sensor connects through about 2 m of cable to a battery-powered, waterproof PVC logger that timestamps readings with an RTC and writes them to microSD.

## Design goals
Small, waterproof sensor pods; up to 12 sensors per logger; sensors can be detached individually; RTC timestamps; months of runtime on rechargeable cells at ≤1 Hz.

**Design assumptions**: deployment in shallow water (lab tanks or intertidal/subtidal less than about 5 m); Arduino-style firmware; prototype on breakout boards first, then a custom carrier PCB.

---

## 1. System overview

```
  OYSTER (x12)                         PVC LOGGER HOUSING
 ┌──────────────┐  2 m 4-cond cable  ┌────────────────────────────────────────┐
 │ magnet ▲     │  (shielded, PUR)   │ IP68 bulkhead ─► JST-XH ─► Carrier PCB │
 │ ─ ─ ─ gap ─ ─│════════════════════╪═► SP13 4-pin     pigtail   │           │
 │ Hall pod ▼   │                    │  (x12, on end cap)          ├ 3×ADS1115 (12 ch, 16-bit)
 └──────────────┘                    │                             ├ Feather M0 Adalogger (MCU + microSD)
                                     │                             ├ DS3231 RTC
                                     │                             ├ P-FET sensor power switch
                                     │  3× 18650 (1S3P) ──────────►└ reed-switch ON/OFF
                                     └────────────────────────────────────────┘
```

**Identifying sensors:** each bulkhead port is a fixed ADC channel (port 1 → `ch01`, and so on). The connectors, cable plugs and the pod's heat shrink all carry matching numbered labels, and each deployment's metadata sheet records port → sensor ID → oyster ID. Each pod also contains a **DS2401 1-Wire silicon serial number** (§3, §9), so every sensor has a permanent, factory-set 64-bit ID. That ID ties each pod to its calibration even if a label falls off or a cable goes into the wrong port. Unplugged ports are detected automatically (see §4).

---

## 2. Parts list

### 2a. Sensor pod (per sensor; buy 15 to allow spares)
| Item | Recommended part | Notes |
|---|---|---|
| Linear Hall sensor | **TI DRV5055A3QLPG** (TO-92, 3.3 V, 15 mV/mT, ±88 mT) | Analog, ratiometric output, 2.5–5.5 V supply. Also buy a few **A2** (30 mV/mT) and **A1** (60 mV/mT) to test sensitivity against your magnet and gape range. TO-92 is easier to hand-solder than SOT-23. Alternative: Allegro A1324/A1326 (5 V only, so less suitable). |
| Bypass capacitor | 0.1 µF X7R ceramic, 0603 or through-hole | Solder right at the sensor's VCC–GND pins (the datasheet requires it). |
| **Sensor ID chip (required)** | **Analog Devices (Maxim) DS2401+** silicon serial number, **TO-92** | Factory-programmed, unique 64-bit ROM ID. Only 2 pins are used (GND, DATA); it runs on power drawn from the data line, so no VCC connection is needed. Uses the cable's 4th conductor. Buy 20 (15 pods + spares for breadboard testing). |
| Cable | 4-conductor, 24–26 AWG, **shielded, polyurethane (PUR) jacket**, OD 4–6.5 mm to fit the SP13 plug clamp (e.g., igus chainflex CF240.PUR.02.04 or Lutze Superflex Tronic PUR TP 117170; both sold cut-to-length) | Cut 2.1 m (about 7 ft) per sensor. Conductors: VCC, GND, OUT, ID (DS2401 data). Tie the shield to GND at the logger end only. |
| Potting epoxy | **MG Chemicals 832C** (or Loctite EA E-30CL, clear) | Low viscosity, waterproof, electrically insulating. |
| Mold | Silicone mold made with **Smooth-On Mold Star 15** or OOMOO 25 around a 3D-printed or machined master (about 6 × 6 × 20 mm cavity; the extra 5 mm holds the DS2401) | Use Mann Ease Release 200 if needed. |
| Heat shrink (pod) | **Adhesive-lined (dual-wall) 3:1 polyolefin**, 9.5 mm (3/8") for the cable entry and the pod outer sleeve | The adhesive liner seals the cable/pod junction. Use white or a color you can label. |
| Labels | Brady/heat-shrink printable markers, or numbered heat-shrink markers | Number each pod and its plug. |

### 2b. Magnets (per oyster)
| Item | Part | Notes |
|---|---|---|
| Neodymium disc | **N52, 3.2 mm × 1.6 mm (1/8" × 1/16")**, K&J Magnetics D21B-N52; also test D31-N52 (3/16" × 1/16") | Axially magnetized. Nickel-plated, but still coat it in epoxy or CA because nickel corrodes in seawater. Mark the N pole so every oyster is mounted the same way. |

### 2c. Logger electronics
| Item | Part | Qty |
|---|---|---|
| Microcontroller + microSD | **Adafruit Feather M0 Adalogger** (#2796) | 1 |
| ADC | **Adafruit ADS1115 16-bit 4-ch** (#1085), addresses 0x48 / 0x49 / 0x4A | 3 |
| Real-time clock | **Adafruit DS3231 Precision RTC** (#3013) with CR1220 coin cell. The DS3231 chip has a built-in thermometer (used to correct its own clock) that the firmware logs as `rtc_temp_C`. It's only ±3 °C accurate, updates every 64 s, and reads the **housing's internal temperature, not the water's**. | 1 |
| Sensor power switch | P-channel MOSFET (e.g., DMG3415U or AO3401A) + 10 kΩ gate pull-up; or TI TPS22918 load switch | 1 |
| Input conditioning (per channel) | 1 kΩ series resistor + 10 nF to GND (RC filter), 100 kΩ pull-down (unplugged-sensor detect) | 12 each |
| On/off | Normally-open **reed switch** between Feather EN and GND. A "parking" magnet taped to the outside of the housing holds the logger OFF; remove it to start logging. No latch needed. (Battery voltage is read through the Feather's onboard VBAT divider on A7.) | 1 |
| Status LED | Feather's onboard LED (blinks once a minute) | n/a |
| Internal connectors | JST-XH 4-pin headers and housings + crimp pins (or a pre-crimped kit) | 12 sets |
| microSD | 8–32 GB industrial/high-endurance (e.g., SanDisk High Endurance) | 2 |
| Prototype board | Adafruit Perma-Proto full-size, or a half-size breadboard for bench testing | 1–2 |
| Custom carrier PCB (phase 2) | 2-layer board designed in KiCad, ordered from OSH Park/JLCPCB (§5) | 5 |

### 2d. Power
| Item | Part | Notes |
|---|---|---|
| Cells | **3 × protected 18650 Li-ion, 3400–3500 mAh** (Panasonic NCR18650B based, matched batch) | Wired 1S3P, giving about 10 Ah at 3.7 V. |
| Holder | 3 × 18650 **parallel** holder with leads, ending in a JST-PH 2-pin plug for the Feather | Or a single Adafruit 10050 mAh LiPo pack (#5035) if you'd rather not handle loose cells. |
| Charger | **XTAR VC4SL** or **Nitecore SC4** (charge cells outside the housing) | The Feather's onboard charger (about 200 mA) would take more than 50 h to fill 10 Ah. Use it only for top-ups. |

**Power budget** (sampling at 1 Hz, sensors switched on only while sampling):
- 12 sensors × about 6 mA × about 20 ms on-time per second → about 1.4 mA average
- MCU awake about 25 ms per second at about 10 mA → about 0.25 mA
- SD card writes, buffered and flushed once a minute → about 0.3 mA average
- Feather sleep, regulator quiescent current and RTC → about 0.3 mA
- **Total ≈ 2.3 mA ≈ 55 mAh/day.** 10 Ah, derated to about 7.5 Ah usable, gives **about 4.5 months at 1 Hz** and more than a year at 0.2 Hz. Check this on the bench with a µCurrent or Nordic PPK2 (§10).

*Derating* means planning on less than a battery's label capacity. Here the estimate assumes only about 75% of the rated 10 Ah is usable, because cold seawater temperatures, cell aging, protection circuits that cut off before the cell is fully empty, and normal cell-to-cell variation all reduce the charge you can actually draw.

### 2e. Waterproof enclosure
| Item | Part | Notes |
|---|---|---|
| Body | **4" Schedule 40 PVC pipe**, about 30 cm (12") long | 4" is needed to fit 12 bulkhead connectors on one end cap. |
| Connector end | 4" PVC **flat end cap** (solvent-welded) | Drill 12 holes for the bulkheads: an outer ring of 8 and an inner ring of 4, on 22 mm or more centers. Keeping the connectors on the welded end means the cables never twist when the housing is opened. |
| Access end | 4" PVC **cleanout adapter + threaded plug** with an O-ring/gasket | Grease the O-ring with silicone grease (Molykote 111). Optionally wrap the threads with PTFE tape. |
| Solvent weld | Oatey purple primer + PVC cement | |
| Internals | 3D-printed or acrylic sled holding the PCB and battery holder; nylon standoffs | |
| Desiccant | 2–3 indicating silica gel packs (10 g) | Replace them at each battery swap. |
| Mounting | Stainless (316) hose clamps or zip ties onto rebar/stake/rack | |
| *Upgrade option* | Blue Robotics 4" Watertight Enclosure with a 15-hole end cap | Rated to 100+ m, costs about $250 or more. |

### 2f. Cable pass-through and strain relief
- **Detachable (recommended, covers the bonus): Weipu SP13 IP68 4-pin connectors**, panel-mount female socket on the end cap plus a cable-mount male plug on each sensor cable. 13 mm panel hole. Buy 12 sets plus **dust caps** for unused ports (the ports are only IP68 when mated or capped).
  - Seal the bulkhead base to the cap with marine sealant (3M 5200 or 4200) as well as its O-ring.
  - Strain relief at each plug: dual-wall adhesive heat shrink boot over the plug's cable clamp.
- **Fixed (cheaper, not detachable): PG7 nylon IP68 cable glands** (3–6.5 mm cable range), 12 per end cap. Or **Blue Robotics WetLink Penetrators** (M10) if you're using a Blue Robotics housing.
- Inside the housing: adhesive cable-tie mounts and zip ties, so a tug on a cable never loads the solder joints.

### 2g. Adhesives and sealants (oyster attachment; quick-cure)
| Use | Product | Cure |
|---|---|---|
| Primary attachment of pod and magnet to the shell | **Cyanoacrylate gel**: reef-safe coral frag glue (BRS Coral Frag Glue, Seachem Reef Glue) or Loctite Super Glue Gel Control | 10–30 s, faster with accelerator |
| Accelerator | **Bob Smith Insta-Set** or **Zip Kicker** spray | Instant |
| Gap fill / extra strength over the pod | **Epoxy putty**: Milliput Superfine, or an aquarium-safe coral putty (e.g., Two Little Fishies AquaStik) | 5–20 min, works on wet surfaces |
| Wet or underwater attachment (if oysters can't be dried) | **Z-Spar Splash Zone A-788** or AquaStik | Hours (A-788) / about 20 min (AquaStik) |
| Magnet coating | Thin layer of the CA gel or 5-min epoxy (Devcon 5-Minute) | |

Shell prep: scrub the attachment spots with a stiff brush, blot dry, and lightly abrade with sandpaper. Keep the oyster out of water no more than a few minutes, glue, accelerate, and return it to water.

### 2h. Tools
- **Temperature-controlled soldering iron** (rather than a soldering *gun*, which is too hot and too large for electronics): **Pinecil V2** (about $30) or **Hakko FX-888D**; fine conical (TS-B2) and 2 mm chisel tips
- **Lead-free solder**: SAC305, 0.5–0.8 mm, no-clean flux core (e.g., Kester K100LD or Chip Quik SMDSW.020)
- No-clean flux pen, desoldering braid, solder sucker, brass tip cleaner, tip tinner
- Fume extractor (or a fan with a carbon filter), safety glasses
- Helping hands or PCB vise, fine tweezers, flush cutters
- Wire strippers for 22–30 AWG (e.g., Knipex 12 42 195 or Klein 11057), cable jacket stripper
- **JST-XH crimper** (e.g., Engineer PA-09 or IWISS SN-28B)
- **Heat gun** for heat shrink (Wagner or a hot-air station)
- **Multimeter** (continuity, voltage, current); optional Nordic PPK2 power profiler for measuring sleep current
- Digital calipers and a micrometer stage or 3D-printed gape calibration jig (§8)
- PVC: ratcheting PVC cutter or hacksaw, deburring tool, drill + **13 mm step bit** (SP13) or 12.5 mm brad-point bit, center punch, printed hole template
- Epoxy: graduated mixing cups, stir sticks, syringes, small vacuum chamber (optional, removes bubbles), nitrile gloves
- Isopropyl alcohol (99%) and a brush for cleaning off flux
- Brady M510 label maker (already owned) with **M5-375-1-342** heat-shrink sleeve cartridge (3/8", fits 3.18–8.13 mm cable); **M5-187-1-342** (3/16", fits 1.57–3.81 mm) for thin internal wires

---

## 3. Wiring diagram: sensor pod

```
        DRV5055 (TO-92)                                DS2401 (TO-92)
        branded face toward the magnet                 sensor ID chip, behind the DRV5055
        Sensing axis is perpendicular                  (toward the cable)
        to the branded face
          ┌─────────┐                                    ┌─────────┐
          │ 5055A3  │                                    │ DS2401  │
          └─┬──┬──┬─┘                                    └─┬──┬──┬─┘
            1  2  3                                        1  2  3
           VCC GND OUT                                    GND DATA NC (cut off)
            │  │   │                                       │  │
            ├┤├┤   │   C1 = 0.1 µF across pins 1–2,        │  │
            │  │   │   at the sensor body                  │  │
            │  ●───┼───────────────────────────────────────┘  │   ● = one shared GND joint
            │  │   │                                          │
  ══════════╪══╪═══╪══════════════════════════════════════════╪══  4-conductor shielded PUR cable, 2.1 m  ══► SP13 plug
            │  │   │                                          │
            │  │   │   ┌──────────────────────────────────────┘
            │  │   │   └─ GREEN  ─► SP13 pin 4  ID     ─► 1-Wire input on the logger (§9)
            │  │   └───── WHITE  ─► SP13 pin 3  OUT    ─► ADC channel (via RC filter)
            │  └───────── BLACK  ─► SP13 pin 2  GND
            └──────────── RED    ─► SP13 pin 1  VCC    ◄─ 3V3_SW (switched sensor power)
     drain/shield ─ cut back and insulated at the pod ─► SP13 pin 2 (GND), logger end ONLY

  Wire colors depend on the cable you buy. Record the actual mapping and keep it consistent.
  Check the pinout against the DRV5055 datasheet (LPG/TO-92 package, viewed from the
  branded face: pin 1 = VCC, pin 2 = GND, pin 3 = OUT).
  DS2401 TO-92 pinout: pin 1 = GND, pin 2 = DATA, pin 3 = not connected. Confirm it against
  the DS2401 datasheet AND with the breadboard read test (assembly step 1) before soldering.
  The DS2401 has no VCC pin: it powers itself from the pulled-up DATA line.
```

**Pod layout (side view, before potting)**

The DRV5055 sits at the tip of the pod, where it will be closest to the magnet. The DS2401 sits behind it, toward the cable, with its legs pointing forward at the DRV5055 joints. Keeping the DS2401 on the cable side keeps it out of the gap between the sensor and the magnet.

```
  magnet                                                                    cable
  side                                                                      side
  ┌───────────────────────── mold cavity ≈ 6 × 6 × 20 mm ─────────────────────┐
  │  ┌──────┐                                                                 │
  │  │      ├─1──────●═══════════════════════════════════════ RED ════════════╪═══╗
  │  │ DRV  ├─3──────●═══════════════════════════════════════ WHITE ══════════╪═══╣
  │  │ 5055 ├─2──────●═══════════════════════════════════════ BLACK ══════════╪═══╣
  │  │      │        ▲                     ┌────────┐                         │   ║  cable
  │  └──────┘        └───────1─────────────┤        │                         │   ║  jacket
  │   ▲                   ●──2─────────────┤ DS2401 │                         │   ║
  │   branded face        ║                │        │                         │   ║
  │   faces magnet        ║                └────────┘                         │   ║
  │                       ╚═══════════════════════════════════ GREEN ═════════╪═══╝
  └───────────────────────────────────────────────────────────────────────────┘
    ~4 mm   ~3 mm legs     ~4 mm joints + DS2401 legs   ~5 mm DS2401   ~4 mm wires

  ● = solder joint, each covered by a 1.6 mm heat-shrink sleeve.
  The three DRV5055 legs are drawn stacked; pin 2 is drawn last so the GND joint is easy to see.
  C1 (across DRV5055 pins 1–2, at the body) is not drawn. DS2401 pin 3 is cut off.
```

- **GND joint:** DRV5055 pin 2, the black wire and DS2401 pin 1 are soldered in one joint. Bend the DS2401's GND leg forward along the black wire to reach it.
- **DATA joint:** DS2401 pin 2 to the green wire. Place this joint a few millimeters from the GND joint (staggered), so the sleeves don't overlap.
- Red, black and white run past the DS2401 body to the DRV5055. The cured epoxy holds everything in place, but each joint must be sleeved first so nothing can short before or during potting.

**Pod assembly**
1. **Read each DS2401 before soldering (breadboard).** Put the DS2401 in a breadboard. Connect pin 1 → GND, and pin 2 → an Arduino digital pin with a **4.7 kΩ pull-up to 3.3 V**. Run the `OneWire` library's search example (or any 1-Wire address scanner). It should print a 64-bit ROM code whose first byte is the family code **0x01**. This confirms the pinout and that the chip works. Write the ROM code (16 hex digits) on the pod's line in the sensor log, next to its sensor number. If nothing answers, check the wiring against the datasheet before trying again. The 4.7 kΩ pull-up limits the current, so a brief mix-up is unlikely to damage the chip.
2. Strip about 20 mm of jacket. Trim the shield and insulate the drain with small heat shrink.
3. Slide on 1.6 mm heat shrink on each of the 4 conductors (red, black, white, green) and the 9.5 mm (3/8") adhesive-lined heat shrink on the cable.
4. **DRV5055:** solder the cap across VCC–GND (pins 1–2) at the sensor body. Trim the sensor legs to about 3 mm. Solder red → pin 1 and white → pin 3. Don't make the pin 2 joint yet.
5. **DS2401:** cut off pin 3 (NC) flush. Trim pins 1 and 2 to about 3 mm, and bend pin 1 so it reaches the DRV5055 pin 2 joint (see the layout drawing).
6. **GND joint:** hold black, DRV5055 pin 2 and DS2401 pin 1 together and solder them in one joint.
7. **DATA joint:** solder green → DS2401 pin 2. Slide the sleeves over all joints and shrink them.
8. **Bench-test both parts before potting.** With the cable's far end temporarily wired to a breadboard:
   - Hall sensor: power red (VCC) at 3.3 V and black (GND). Check white (OUT) ≈ 1.65 V with no magnet, and that it swings when a magnet approaches.
   - ID chip: connect green to the Arduino 1-Wire pin (with the 4.7 kΩ pull-up) and black to GND. Read the ROM code and check it matches the one you logged in step 1. A failed read here usually means a cold joint or a short at the GND/DATA joints.
   - Fix anything now. Once potted, nothing can be repaired.
9. Place in the silicone mold with the DRV5055's branded face flush to the mold's "top" and the DS2401 toward the cable (mark the cable so the orientation is obvious). Pour 832C epoxy (degas if possible) and cure per the datasheet (about 24 h at room temperature, or faster with heat).
10. Demold, then shrink the 9.5 mm adhesive-lined 3:1 tube over the pod and about 20 mm of cable for a sealed, tidy finish.
11. Label with the sensor number at the pod and at the plug end.
12. At the logger end, assemble the SP13 male plug: VCC → pin 1, GND → pin 2, OUT → pin 3, ID → pin 4. Shield goes to GND (pin 2) at this end only. Add a heat-shrink boot.
13. Re-read the ROM code through the SP13 plug (pin 4 = DATA, pin 2 = GND) to confirm the finished sensor. This checks the potting and plug wiring.

---

## 4. Wiring diagram: logger (carrier board)

```
                         ┌──────────────────────── 3V3 (Feather regulator) ───────────────────┐
                         │                                                                    │
  18650 ×3 (1S3P) ─ JST-PH ─► Feather M0 Adalogger                                           │
       │                     │  A7 ◄── VBAT/2 (divider is onboard the Feather)                │
       │                     │  EN ──── reed switch (NO) ──── GND   (magnet present = OFF)    │
       │                     │                                                                │
       │                     │  SDA ──┬─────────┬─────────┬──────────┐                        │
       │                     │  SCL ──┼──┬──────┼──┬──────┼──┬───────┼──┐                     │
       │                     │        │  │      │  │      │  │       │  │                     │
       │                     │    ADS1115  ADS1115  ADS1115      DS3231 RTC                   │
       │                     │    ADDR→GND ADDR→VDD ADDR→SDA     SQW/INT ──► D11 (wake IRQ)  │
       │                     │     0x48     0x49     0x4A        VCC→3V3, VBAT=CR1220         │
       │                     │    A0-A3    A0-A3    A0-A3                                     │
       │                     │    ch1-4    ch5-8    ch9-12                                    │
       │                     │                                                                │
       │                     │  D12 ──► P-FET gate (10k pull-up to 3V3 keeps sensors OFF)     │
       │                     │           3V3 ─► [S  P-FET  D] ─► 3V3_SW rail ─► all 12 ports  │
                                                                                              
  Per channel n (×12):
     Port n pin1 (VCC) ◄── 3V3_SW
     Port n pin2 (GND) ◄── GND (+ cable shield)
     Port n pin3 (OUT) ──[1k]──┬──┬──► ADS1115 AINx
                               │  │
                           10nF│  [100k]   (pull-down: unplugged port reads ≈ 0 V;
                               │  │         a plugged-in sensor at zero field reads ≈ 1.65 V)
                              GND GND
     Port n pin4 (ID)  ──► 1-Wire input for that port (DS2401 in the pod, §9), 4.7k pull-up to 3V3

  ADS1115 settings: PGA ±4.096 V, 860 SPS, single-shot.
  Bypass: 0.1 µF at each ADS1115 VDD and 10 µF bulk on 3V3_SW.
```

**Measurement cycle** (each wake-up):
1. The DS3231 alarm, or the M0's internal RTC timer disciplined by the DS3231, wakes the MCU.
2. D12 goes LOW, switching on 3V3_SW. Wait about 1 ms (DRV5055 power-up is about 300 µs, plus RC filter settling).
3. Read 12 channels (4 per ADS1115) and VBAT.
4. D12 goes HIGH, switching off the sensors.
5. Append `ISO8601_timestamp, ch01…ch12 (mV), vbat, rtc_temp_C` to a RAM buffer. Flush to SD every 60 samples.
6. Go back to standby sleep.

---

## 4b. Building it without a custom PCB
**Start here.** [hardware/breadboard_build.md](hardware/breadboard_build.md) gives a hole-by-hole layout and wiring list on two Adafruit half-size boards. Test it on a solderless breadboard, then solder the same layout onto Perma-Proto half-size boards for deployment.

---

## 5. Carrier PCB (phase 2, optional; only if building many loggers)
- 2-layer KiCad design, about 90 × 70 mm, sized to the 4" pipe's internal diameter (about 102 mm).
- Footprints: Feather socket headers; 3 ADS1115 breakout headers (or bare ADS1115 IDGS chips); DS3231 breakout header (or a bare DS3231SN + CR1220 holder); P-FET; 12 × (1 kΩ, 10 nF, 100 kΩ); 12 × JST-XH 4-pin; battery JST-PH input; reed-switch header; 1-Wire pull-up; optional ESD TVS array (TI TPD4E05U06) on the port lines, since the cables are long and the board is outdoors.
- Ground pour on both layers; route analog lines away from the SD/SPI lines.
- Ports arranged so their numbering matches the bulkhead numbering (silkscreen "P1…P12").
- Order 5 boards from OSH Park or JLCPCB (about $10–30).
- KiCad project will live in `hardware/gape-logger-pcb/` (not started yet).

---

## 6. Enclosure assembly
1. Cut 4" PVC to about 30 cm. Deburr.
2. Print a 1:1 hole template for the flat end cap (8 holes on a 75 mm circle, 4 on a 35 mm circle). Center-punch, drill with the step bit, and dry-fit the SP13 sockets.
3. Install the sockets with their O-rings plus a bead of 3M 4200 on the outside face. Torque the nuts. Number the ports 1–12 on the outside with an engraved or paint-pen label.
4. Solder or crimp 10 cm internal pigtails from each socket to a JST-XH housing.
5. Solvent-weld the end cap (primer, then cement) to the pipe; solvent-weld the cleanout adapter to the other end.
6. Build the internal sled (PCB + battery holder + desiccant), held in place with a friction fit or a foam spacer.
7. **Leak test**: seal the empty housing with a paper towel inside, all ports capped, and submerge it for 24 h at deployment depth (or in a deep bucket). Check for dampness.

---

## 7. Detachable sensors (bonus)
The **SP13 bulkhead/plug pairs** (§2f) handle this. Plug in only the sensors you need and cap the rest. Firmware treats a channel reading below about 0.2 V as "not connected" and writes `NA` for it, so the data file always has 12 columns in fixed port order. Sensors can be stored, re-potted or replaced on their own. Keep the dust caps on any unmated plug or socket, and grease the mated O-rings lightly.

---

## 8. Calibration (each sensor + magnet pair)
- Make a jig: a calipers- or micrometer-driven stage (or a 3D-printed stepped block) holding the pod and magnet at known separations of 0–25 mm in 0.5–1 mm steps.
- Record mV vs. distance for each sensor–magnet pair, in seawater at deployment temperature if possible.
- Fit field vs. distance (approximately inverse-cube, B ∝ 1/(d+d₀)³, or a 3rd–4th order polynomial or spline) and store the coefficients per sensor, keyed by the pod's DS2401 ROM code (§9).
- Temperature drift: N52 loses about 0.12% of its field per °C, and DRV5055 sensitivity also drifts slightly. Correcting for this needs **water temperature** measured near the oysters (e.g., a separate temperature logger). The logged `rtc_temp_C` (DS3231 internal, ±3 °C, housing air) only shows large swings and isn't suitable for correction.
- After attaching to an oyster, record the reading when the valves are fully closed (gently pressed) as the zero-gape reference.

---

## 9. Hardware sensor IDs (DS2401, required)
Every pod contains an **Analog Devices (Maxim) DS2401+** silicon serial number (TO-92). Its unique, factory-set 64-bit ROM code is the sensor's permanent ID. It is wired between the cable's 4th conductor (green → SP13 pin 4, DATA) and GND (SP13 pin 2). Wiring, layout and assembly steps are in §3.

**Why it's required:** calibration curves (§8) belong to a specific pod. Labels can fall off or be misread, and a cable can be plugged into the wrong port. The ROM code is read electrically, so the data file always records which physical sensor was on which port.

**Sensor log:** keep one row per pod with the sensor number (printed label), the ROM code (16 hex digits, family code `01` first), the DRV5055 variant, the build date and the calibration file. Record the ROM code at assembly step 1 and check it again at steps 8 and 13.

**Logger side (not built yet):**
- Each port's pin 4 needs its own 1-Wire input. All 12 DS2401s can't share one bus, because the logger would then see the IDs but not which port each one is on.
- Options: two **DS2482-800** I²C-to-1-Wire bridges (8 channels each, built-in pull-ups, on the existing I²C bus); or a 16-channel analog multiplexer such as the CD74HC4067 in front of one GPIO plus a 4.7 kΩ pull-up. The Feather doesn't have 12 free GPIOs for one pin per port.
- Firmware: at start-up (and when a port changes from `NA` to connected), read each port's ROM code and write a `port → ROM code` header to the data file and an entry to `events.txt`. This is not in `gape_logger.ino` yet.
- Until the logger side exists, the ROM codes are still useful: read them on the bench with an Arduino (§3, step 1) and record them on the deployment metadata sheet with the port numbers.

---

## 10. Firmware and verification
**Firmware** (Arduino IDE / PlatformIO, in `firmware/gape_logger/`):
- Libraries: `Adafruit_ADS1X15`, `RTClib`, `SdFat`, `ArduinoLowPower`
- A `config.txt` on the SD card sets the sample interval (s), the enabled ports and the deployment ID
- Writes a daily CSV `YYYYMMDD_<deployID>.csv`. Watchdog enabled. LED blinks once a minute as a heartbeat.

**Bench verification**
1. Single sensor on a breadboard: output is about 1.65 V at zero field, changes monotonically as a magnet approaches, and the calibration curve repeats across 3 runs.
2. Full 12-channel prototype: all ports read correctly, an unplugged port shows `NA`, timestamps are continuous, and nothing drifts over 48 h.
3. **Current measurement** with a PPK2/µCurrent: confirm the average is ≤ 2.5 mA at 1 Hz, then extrapolate battery life.
4. 2-week soak test in a seawater tank with dummy (magnet-on-shell) or live oysters. Check for corrosion, leaks and data integrity.
5. Field pilot with 3–4 oysters before the full 12-sensor deployment.

---

## Repository layout
| Path | Contents |
|---|---|
| `README.md` | This build guide |
| `hardware/breadboard_build.md` | Hole-by-hole breadboard / Perma-Proto build guide |
| `hardware/parts_list.csv` | Bill of materials: quantities, suppliers, part numbers, estimated costs |
| `firmware/gape_logger/gape_logger.ino` | Logger firmware (Feather M0 Adalogger) |
| `firmware/gape_logger/config.txt` | Example SD-card config file |
| `hardware/gape-logger-pcb/` | *(phase 2)* KiCad carrier board |
