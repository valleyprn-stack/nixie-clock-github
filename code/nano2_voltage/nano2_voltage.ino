/*
 * ═══════════════════════════════════════════════════════════
 *      NANO 2 - VOLTAGE MASTER (Hour Ones) - U8G2 V5 ENHANCED
 * ═══════════════════════════════════════════════════════════
 * 
 * Position: Second from left
 * Displays: Second digit (hour ones: 0-9) + AM/PM indicator + VOLTAGE!
 * Rotation: 3 (pins on RIGHT, top faces RIGHT)
 * 
 * V5 ENHANCED FEATURES:
 * - Reads battery voltage from A0 pin (voltage sensor module)
 * - Multi-sample averaging for stable readings
 * - Calibration constant for accuracy
 * - 2 decimal precision (4.23V instead of 4.2V)
 * - Injects voltage data into serial stream for Nano 3
 * 
 * CALIBRATION INSTRUCTIONS:
 * 1. Measure actual battery voltage with multimeter
 * 2. Compare to voltage shown on this display
 * 3. Adjust VOLTAGE_CALIBRATION below to match
 *    Example: If multimeter shows 4.15V but display shows 4.20V
 *             Change calibration from 1.0 to 0.988 (4.15/4.20)
 * 
 * ═══════════════════════════════════════════════════════════
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <SoftwareSerial.h>

#define OLED_CS   4
#define OLED_DC   6
#define OLED_RST  10
#define SW_RX     7
#define SW_TX     8
#define VOLTAGE_PIN A0  // V5: Voltage detection module signal

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI display(U8G2_R3, OLED_CS, OLED_DC, OLED_RST);
SoftwareSerial slaveSerial(SW_RX, SW_TX);

byte hours = 0;
byte minutes = 0;
byte seconds = 0;
bool isPM = false;
byte theme = 0;
byte settingMode = 0;
float batteryVoltage = 3.7;
unsigned long lastVoltageRead = 0;
String incomingData = "";
unsigned long lastReceive = 0;

// ═══════════════════════════════════════════════════════════
//  V5 ENHANCED VOLTAGE MONITORING CONFIGURATION
// ═══════════════════════════════════════════════════════════

// CALIBRATION: Adjust this to match your multimeter reading
// Default 1.0 means no adjustment
// If display reads HIGH: use value < 1.0 (e.g., 0.95)
// If display reads LOW: use value > 1.0 (e.g., 1.05)
const float VOLTAGE_CALIBRATION = 1.14;

// Number of ADC samples to average (higher = more stable, but slower)
const int VOLTAGE_SAMPLES = 10;

// Voltage divider math for HiLetgo module:
// Module has 5:1 divider built in
// So 0-25V input becomes 0-5V output to Arduino
// Formula: (ADC/1023) * 5V (Arduino ref) * 5 (module divider) = actual voltage
const float ADC_REFERENCE = 5.0;
const float MODULE_DIVIDER = 5.0;

// ═══════════════════════════════════════════════════════════

void setup() {
  pinMode(VOLTAGE_PIN, INPUT);
  
  slaveSerial.begin(9600);
  delay(1000);
  
  display.begin();
  delay(450);
  
  // Startup animation
  for(int i = 0; i < 3; i++) {
    display.clearBuffer();
    display.drawBox(0, 0, 64, 128);
    display.sendBuffer();
    delay(150);
    display.clearBuffer();
    display.sendBuffer();
    delay(150);
  }
  
  display.setFont(u8g2_font_logisoso92_tn);
  for(int i = 0; i <= 9; i++) {
    display.clearBuffer();
    char str[2] = {'0' + i, '\0'};
    display.drawStr(2, 108, str);
    display.sendBuffer();
    delay(80);
  }
  delay(300);
  
  // Initial voltage read
  readBatteryVoltage();
}

void loop() {
  // Read voltage every 5 seconds
  if(millis() - lastVoltageRead >= 5000) {
    lastVoltageRead = millis();
    readBatteryVoltage();
  }
  
  while(slaveSerial.available() > 0) {
    char c = slaveSerial.read();
    
    if(c == '\n') {
      parseTime(incomingData);
      
      // Forward WITH voltage data injected!
      slaveSerial.print(hours);
      slaveSerial.print(":");
      if(minutes < 10) slaveSerial.print("0");
      slaveSerial.print(minutes);
      slaveSerial.print(":");
      slaveSerial.print(seconds);
      slaveSerial.print(":");
      slaveSerial.print(isPM ? 1 : 0);
      slaveSerial.print(":");
      slaveSerial.print(theme);
      slaveSerial.print(":");
      slaveSerial.print(settingMode);
      slaveSerial.print(":");
      slaveSerial.print(batteryVoltage, 2);  // 2 decimal places!
      slaveSerial.println();
      
      incomingData = "";
      lastReceive = millis();
    } else {
      incomingData += c;
    }
  }
  
  drawDisplay();
  delay(50);
}

// ═══════════════════════════════════════════════════════════
//  V5 ENHANCED: Multi-sample averaged voltage reading
// ═══════════════════════════════════════════════════════════
void readBatteryVoltage() {
  long sum = 0;
  
  // Take multiple samples and average them
  for(int i = 0; i < VOLTAGE_SAMPLES; i++) {
    sum += analogRead(VOLTAGE_PIN);
    delay(5);  // Small delay between samples
  }
  
  // Calculate average
  float avgRaw = sum / (float)VOLTAGE_SAMPLES;
  
  // Convert to voltage with calibration
  // Formula: (avgRaw / 1023) * Arduino_ref * module_divider * calibration
  batteryVoltage = (avgRaw / 1023.0) * ADC_REFERENCE * MODULE_DIVIDER * VOLTAGE_CALIBRATION;
  
  // Constrain to realistic battery range
  batteryVoltage = constrain(batteryVoltage, 3.0, 4.2);
}

void parseTime(String data) {
  // V5: Simplified protocol - no voltage in incoming data from Master
  int colonPos = data.indexOf(':');
  int colonPos2 = data.indexOf(':', colonPos + 1);
  int colonPos3 = data.indexOf(':', colonPos2 + 1);
  int colonPos4 = data.indexOf(':', colonPos3 + 1);
  int colonPos5 = data.indexOf(':', colonPos4 + 1);
  
  if(colonPos > 0) {
    hours = data.substring(0, colonPos).toInt();
    minutes = data.substring(colonPos + 1, colonPos2).toInt();
    seconds = data.substring(colonPos2 + 1, colonPos3).toInt();
    isPM = (data.substring(colonPos3 + 1, colonPos4).toInt() == 1);
    theme = data.substring(colonPos4 + 1, colonPos5).toInt();
    settingMode = data.substring(colonPos5 + 1).toInt();
  }
}

void drawDisplay() {
  display.clearBuffer();
  
  byte displayHour = hours;
  if(displayHour == 0) displayHour = 12;
  if(displayHour > 12) displayHour -= 12;
  
  byte myDigit = displayHour % 10;
  
  bool shouldShow = true;
  if(settingMode == 1 && (millis() / 400) % 2) shouldShow = false;
  
  if(shouldShow) {
    drawNixieDigit(2, 108, myDigit, theme);
  }
  
  drawOutline(theme);
  
  // V5 ENHANCED: Display voltage with 2 decimal places at top
  display.setFont(u8g2_font_5x7_tr);
  char voltStr[6];
  dtostrf(batteryVoltage, 4, 2, voltStr);  // 4 total chars, 2 decimals (e.g., "4.23")
  display.drawStr(34, 7, voltStr);
  display.drawStr(56, 7, "V");
  
  // AM/PM indicator
  bool showAMPM = true;
  if(settingMode == 4 && (millis() / 400) % 2) showAMPM = false;
  
  if(showAMPM) {
    display.setFont(u8g2_font_helvB14_tr);
    display.drawStr(8, 127, isPM ? "PM" : "AM");
  }
  
  // Connection lost indicator
  if(millis() - lastReceive > 3000) {
    display.setFont(u8g2_font_helvB14_tr);
    display.drawStr(46, 14, "X");
  }
  
  display.sendBuffer();
}

void drawNixieDigit(int x, int y, byte digit, byte currentTheme) {
  char str[2];
  str[0] = '0' + digit;
  str[1] = '\0';
  
  display.setFont(u8g2_font_logisoso92_tn);
  
  switch(currentTheme) {
    case 0: {
      display.drawStr(x, y, str);
      break;
    }
      
    case 1: {
      display.drawStr(x, y, str);
      for(int i = 0; i < 12; i++) {
        if((millis() + i * 100) % 600 < 300) {
          display.drawBox(random(0, 64), random(0, 120), 2, 2);
        }
      }
      break;
    }
      
    case 2: {
      display.drawStr(x, y, str);
      int scanY = (millis() / 40) % 120;
      for(int i = 0; i < 64; i += 3) {
        display.drawPixel(i, scanY);
        display.drawPixel(i, (scanY + 30) % 120);
      }
      break;
    }
      
    case 3: {
      display.drawStr(x, y, str);
      for(int col = 0; col < 8; col++) {
        int dropY = ((millis() / 15) + col * 12) % 128;
        for(int trail = 0; trail < 3; trail++) {
          int py = dropY - (trail * 6);
          if(py >= 0 && py < 128) {
            display.drawPixel(col * 8, py);
          }
        }
      }
      break;
    }
      
    case 4: {
      display.drawStr(x, y, str);
      for(int fx = 0; fx < 64; fx += 2) {
        int flameHeight = 5 + random(0, 8) + sin((millis() / 100.0) + fx * 0.5) * 3;
        for(int fy = 0; fy < flameHeight; fy++) {
          if(random(0, 100) > 30) {
            display.drawPixel(fx, 127 - fy);
          }
        }
      }
      break;
    }
      
    case 5: {
      int pulsePhase = (millis() / 15) % 100;
      int intensity = abs(pulsePhase - 50);
      display.drawStr(x, y, str);
      if(intensity > 25) display.drawStr(x+1, y, str);
      break;
    }
      
    case 6: {
      display.drawStr(x, y, str);
      display.drawStr(x+1, y, str);
      if((millis() / 50) % 20 > 18) display.drawStr(x-1, y, str);
      break;
    }
      
    case 7: {
      display.drawStr(x, y, str);
      for(int col = 0; col < 8; col++) {
        int codeY = ((millis() / 20) + col * 15) % 128;
        for(int i = 0; i < 4; i++) {
          int cy = codeY - (i * 8);
          if(cy >= 0 && cy < 128 && random(0, 100) > 50) {
            display.drawPixel(col * 8 + random(0, 4), cy);
          }
        }
      }
      break;
    }
      
    case 8: {
      display.drawStr(x, y, str);
      if(random(0, 100) > 85) {
        display.clearBuffer();
        display.sendBuffer();
        delay(random(20, 80));
        display.clearBuffer();
        display.drawStr(x, y, str);
      }
      break;
    }
      
    case 9: {
      if((millis() / 500) % 2) {
        display.drawStr(x, y, str);
      }
      break;
    }
      
    case 10: {
      display.drawStr(x, y, str);
      if(random(0, 100) > 90) {
        for(int i = 0; i < 20; i++) {
          display.drawPixel(random(0, 64), random(0, 128));
        }
      }
      break;
    }
  }
}

void drawOutline(byte currentTheme) {
  switch(currentTheme) {
    case 0:
    case 8:
    case 9:
    case 10: {
      display.drawRFrame(2, 10, 60, 108, 6);
      break;
    }
      
    case 1: {
      for(int i = 2; i < 62; i += 2) {
        if((millis() / 100 + i) % 8 < 4) {
          display.drawPixel(i, 10);
          display.drawPixel(i, 117);
        }
      }
      for(int i = 10; i < 118; i += 2) {
        if((millis() / 100 + i) % 8 < 4) {
          display.drawPixel(2, i);
          display.drawPixel(61, i);
        }
      }
      break;
    }
      
    case 2: {
      display.drawFrame(2, 10, 60, 108);
      break;
    }
      
    case 3: {
      for(int i = 2; i < 62; i += 4) {
        display.drawVLine(i, 10, 15);
        display.drawVLine(i, 103, 15);
      }
      display.drawHLine(2, 10, 20);
      display.drawHLine(42, 10, 20);
      display.drawHLine(2, 117, 20);
      display.drawHLine(42, 117, 20);
      break;
    }
      
    case 4: {
      break;
    }
      
    case 5: {
      int pulsePhase = (millis() / 15) % 100;
      int thickness = map(abs(pulsePhase - 50), 0, 50, 1, 3);
      for(int t = 0; t < thickness; t++) {
        display.drawRFrame(2+t, 10+t, 60-(t*2), 108-(t*2), 6);
      }
      break;
    }
      
    case 6: {
      display.drawRFrame(2, 10, 60, 108, 6);
      display.drawRFrame(4, 12, 56, 104, 5);
      break;
    }
      
    case 7: {
      display.drawHLine(2, 10, 12);
      display.drawVLine(2, 10, 12);
      display.drawHLine(50, 10, 12);
      display.drawVLine(61, 10, 12);
      display.drawHLine(2, 117, 12);
      display.drawVLine(2, 106, 12);
      display.drawHLine(50, 117, 12);
      display.drawVLine(61, 106, 12);
      break;
    }
  }
}
