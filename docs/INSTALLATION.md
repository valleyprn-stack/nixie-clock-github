# Installation Guide

Complete step-by-step guide for setting up the OLED Nixie Clock.

## Prerequisites

### Software
- Arduino IDE (1.8.x or 2.x)
- U8g2 Library (install via Library Manager)
- RTClib Library (install via Library Manager)

### Hardware Assembled
- All four Arduino Nanos ready
- OLED displays connected via SPI
- DS3231 RTC connected to Nano 1 (Master)
- Voltage sensor connected to Nano 2
- Serial daisy-chain wired between all Nanos
- Button connected to Nano 1

---

## Part 1: Code Upload

### Upload Order (Important!)
Upload in this exact sequence to avoid communication mismatches:

| Order | Nano | Folder | Function |
|-------|------|--------|----------|
| 1 | Nano 1 | `code/nano1_master/` | Master - RTC, buttons, hour tens |
| 2 | Nano 2 | `code/nano2_voltage/` | Voltage display, hour ones |
| 3 | Nano 3 | `code/nano3_gauge/` | Battery gauge, minute tens |
| 4 | Nano 4 | `code/nano4_display/` | Minute ones display |

### Arduino IDE Settings
- **Board:** Arduino Nano
- **Processor:** ATmega328P (Old Bootloader)
- **Port:** Select correct COM port for each Nano

### Upload Process
1. Connect Nano 1 via USB
2. Open `code/nano1_master/nano1_master.ino`
3. Click Upload, wait for "Done uploading"
4. Disconnect and repeat for remaining Nanos in order

---

## Part 2: Wiring Reference

### Pin Assignments

**Nano 1 (Master)**
| Pin | Connection |
|-----|------------|
| D4 | OLED CS |
| D6 | OLED DC |
| D10 | OLED RST |
| D11 | OLED MOSI (shared SPI) |
| D13 | OLED SCK (shared SPI) |
| D2 | Button (to GND) |
| D8 | TX → Nano 2 RX |
| A4 | RTC SDA |
| A5 | RTC SCL |

**Nano 2 (Voltage)**
| Pin | Connection |
|-----|------------|
| D4 | OLED CS |
| D6 | OLED DC |
| D10 | OLED RST |
| D11/D13 | OLED SPI |
| RX | ← Nano 1 TX |
| D8 | TX → Nano 3 RX |
| A0 | Voltage sensor signal |

**Nano 3 (Gauge)**
| Pin | Connection |
|-----|------------|
| D4 | OLED CS |
| D6 | OLED DC |
| D10 | OLED RST |
| D11/D13 | OLED SPI |
| RX | ← Nano 2 TX |
| D8 | TX → Nano 4 RX |

**Nano 4 (Display)**
| Pin | Connection |
|-----|------------|
| D4 | OLED CS |
| D6 | OLED DC |
| D10 | OLED RST |
| D11/D13 | OLED SPI |
| RX | ← Nano 3 TX |

### Power Wiring
- All Nanos share 5V and GND rails
- 5V comes from boost converter (set to 5.0V)
- Boost converter input from battery pack
- TP4056 charges batteries via USB-C

### Voltage Sensor Wiring
```
Voltage Sensor Module
├── VCC → 5V rail
├── GND → GND rail
├── S (Signal) → Nano 2 Pin A0
└── + Input → Battery positive (before boost converter)
```

---

## Part 3: Initial Power-On Test

1. **Power on the clock**
2. **Watch for startup animations** on all four displays (flash sequence + count-up)
3. **Verify basic operation:**
   - [ ] All four displays show time
   - [ ] Screen 2 shows voltage at top (e.g., "4.23 V")
   - [ ] Screen 3 shows battery gauge with percentage
   - [ ] Themes change when you tap the button
   - [ ] No "X" marks on any screen (connection OK)

If basic operation works, proceed to calibration.

---

## Part 4: Voltage Calibration

See [CALIBRATION.md](CALIBRATION.md) for detailed instructions.

### Quick Calibration Steps:
1. Measure battery with multimeter
2. Compare to Screen 2 display
3. Calculate: `Multimeter ÷ Display = Calibration factor`
4. Update `VOLTAGE_CALIBRATION` constant in nano2 code
5. Re-upload to Nano 2 only

---

## Part 5: Full System Test

### Basic Function Test
- [ ] All four digits display correctly
- [ ] Time advances properly every second
- [ ] AM/PM indicator shows correct state
- [ ] Voltage reading accurate (within 0.02V of multimeter)
- [ ] Battery percentage on Screen 3 makes sense

### Theme Test
- [ ] Press button to cycle through all 11 themes
- [ ] All themes work on all screens
- [ ] Themes synchronize across all displays

### Time Setting Test
- [ ] Hold button 5+ seconds to enter time setting
- [ ] Hour adjustment works (digit 1 blinks)
- [ ] 2.5 sec hold switches to minute mode
- [ ] Minute adjustment works
- [ ] Switch to seconds mode
- [ ] Switch to AM/PM mode
- [ ] 5 second hold exits and saves to RTC

---

## Troubleshooting

### Voltage shows 0.00V or 5.00V
**Problem:** Signal wire not connected properly
- Check voltage signal wire is securely in Nano 2 A0
- Verify voltage module has power (VCC to 5V, GND to ground)

### Voltage reading jumps around
**Problem:** Loose connection or electrical noise
- Check all voltage module connections are secure
- Verify signal wire isn't near high-current wires
- Code has 10-sample averaging built in

### Voltage reads wrong by consistent amount
**Problem:** Needs calibration
- Follow calibration procedure in [CALIBRATION.md](CALIBRATION.md)

### Screen 3 battery gauge shows "0%"
**Problem:** Not receiving voltage data from Nano 2
- Check serial connection between Nano 2 TX and Nano 3 RX
- Verify Nano 2 shows voltage correctly
- Re-upload code to Nano 2 and Nano 3

### Displays out of sync
**Problem:** Serial communication issue
- Check all serial TX/RX connections between nanos
- Re-upload all code in correct order (1, 2, 3, 4)
- Verify baud rate is 9600 on all units

### Can't upload code to Nano
**Problem:** USB connection or Arduino IDE issue
- Check USB cable is data cable (not just power)
- Select correct board: "Arduino Nano"
- Select correct processor: "ATmega328P (Old Bootloader)"
- Select correct port
- Try different USB port on computer

---

## Battery Voltage Reference

| Voltage | Percentage | Status |
|---------|------------|--------|
| 4.20V | 100% | Fully charged |
| 4.10V | ~90% | Excellent |
| 4.00V | ~80% | Very good |
| 3.90V | ~70% | Good |
| 3.80V | ~60% | Good |
| 3.70V | ~50% | Fair (nominal) |
| 3.60V | ~30% | Getting low |
| 3.50V | ~15% | Low |
| 3.40V | ~5% | Very low |
| 3.00V | 0% | Charge now! |

---

## Success Criteria

Your clock is working perfectly when:

### Performance
- ✅ All themes work smoothly on all displays
- ✅ No rendering issues

### Voltage Monitoring
- ✅ Screen 2 shows voltage to 2 decimal places
- ✅ Voltage matches multimeter within 0.02V
- ✅ Voltage decreases slowly over time
- ✅ Battery gauge percentage matches voltage

### Time Functions
- ✅ Time keeps accurate (with RTC)
- ✅ Button controls work for time setting
- ✅ Theme switching works
- ✅ AM/PM indicator correct

---

## Next Steps

Once everything is working:
1. Assemble into the 3D printed enclosure
2. Run for 24 hours to verify stability
3. Enjoy your nixie-style OLED clock!
