# VOLTAGE CALIBRATION QUICK REFERENCE

## 🎯 Goal
Make your clock's voltage display match your multimeter reading perfectly.

---

## ⚡ Quick Steps

### 1. Measure with Multimeter
```
Multimeter Reading: ___.___ V
```
(Write it down!)

### 2. Read Clock Display
```
Clock Display (Screen 2): ___.___ V
```

### 3. Calculate
```
Calibration Factor = Multimeter ÷ Clock Display

Example:
4.17 ÷ 4.23 = 0.986
```

### 4. Update Code
Open: `v5/nano2_hour_ones_u8g2/nano2_hour_ones_u8g2.ino`

Find (around line 51):
```cpp
const float VOLTAGE_CALIBRATION = 1.0;
```

Change to your calculated value:
```cpp
const float VOLTAGE_CALIBRATION = 0.986;  // Your value here
```

### 5. Re-Upload
Upload to **Nano 2 ONLY** (don't need to touch others)

### 6. Verify
Power cycle and check - should match within 0.02V!

---

## 📊 Common Calibration Values

### If display reads HIGH:
```
Display: 4.30V, Multimeter: 4.20V
→ VOLTAGE_CALIBRATION = 0.977

Display: 4.25V, Multimeter: 4.15V  
→ VOLTAGE_CALIBRATION = 0.976

Display: 4.20V, Multimeter: 4.10V
→ VOLTAGE_CALIBRATION = 0.976
```

### If display reads LOW:
```
Display: 4.10V, Multimeter: 4.20V
→ VOLTAGE_CALIBRATION = 1.024

Display: 4.15V, Multimeter: 4.25V
→ VOLTAGE_CALIBRATION = 1.024

Display: 4.05V, Multimeter: 4.15V
→ VOLTAGE_CALIBRATION = 1.025
```

---

## 🔧 Advanced Tuning

### If readings still slightly off after calibration:

**Check Arduino's actual reference voltage:**
Most Arduinos use 5.0V as ADC reference, but it can vary from 4.8V to 5.2V.

If you have a multimeter:
1. Measure voltage between Arduino's 5V pin and GND
2. If it's NOT 5.0V, update this line in the code:
   ```cpp
   const float ADC_REFERENCE = 5.0;  // Change to your measured value
   ```

**Example:**
If Arduino's 5V pin actually measures 4.95V:
```cpp
const float ADC_REFERENCE = 4.95;
```

---

## ✅ Success Check

After calibration:
- [ ] Multimeter and clock within 0.02V
- [ ] Voltage reading stable (not jumping around)
- [ ] Voltage slowly decreases over hours/days
- [ ] Battery percentage on Screen 3 makes sense

---

## 🆘 Troubleshooting

**Still way off after calibration?**
- Check voltage sensor signal wire connected to Nano 2 A0
- Verify voltage sensor has power (5V and GND)
- Make sure using the HiLetgo 0-25V module (or compatible)

**Reading jumps around wildly?**
- Averaging is enabled (10 samples), should be stable
- Check for loose connections
- Keep signal wire away from high-current wires

**Shows 0.00V or 5.00V?**
- Signal wire disconnected or wrong pin
- Voltage sensor not powered
- Check connections

---

## 📝 Notes

- **You only need to calibrate ONCE** - the value stays in code
- **If you change batteries**, no recalibration needed
- **If you move to different Arduino**, might need minor recalibration
- **2 decimal precision** means you'll see 4.23V, not just 4.2V
- **Readings update every 5 seconds** with 10-sample averaging

---

## 🎓 Understanding the Math

Your voltage sensor module divides incoming voltage by 5:
```
Battery: 4.2V → Module output: 0.84V → Arduino ADC: 172
```

Code converts back:
```
(172 / 1023) × 5.0V × 5 × CALIBRATION = 4.2V
   ↑           ↑      ↑       ↑
   ADC value   Arduino Module  Your
               ref     ratio   tuning
```

The calibration factor accounts for:
- Resistor tolerances in voltage divider
- Arduino ADC variations  
- Reference voltage differences
