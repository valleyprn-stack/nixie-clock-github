/*
 * ═══════════════════════════════════════════════════════════
 *     NANO 3 - MINUTE TENS + BATTERY GAUGE - U8G2 V4 FINAL
 * ═══════════════════════════════════════════════════════════
 * 
 * Position: Third from left
 * Displays: Minute tens (0-5) + BATTERY GAUGE at top!
 * Rotation: 1 (pins on RIGHT, top faces LEFT)
 * 
 * V4 FEATURE: Shows battery percentage and visual gauge!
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

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI display(U8G2_R1, OLED_CS, OLED_DC, OLED_RST);
SoftwareSerial slaveSerial(SW_RX, SW_TX);

byte hours = 0;
byte minutes = 0;
byte seconds = 0;
bool isPM = false;
byte theme = 0;
byte settingMode = 0;
float batteryVoltage = 3.7;
String incomingData = "";
unsigned long lastReceive = 0;

void setup() {
  slaveSerial.begin(9600);
  delay(1000);
  
  display.begin();
  delay(450);
  
  // Startup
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
  for(int i = 0; i <= 5; i++) {
    display.clearBuffer();
    char str[2] = {'0' + i, '\0'};
    display.drawStr(2, 108, str);
    display.sendBuffer();
    delay(80);
  }
  delay(300);
}

void loop() {
  while(slaveSerial.available() > 0) {
    char c = slaveSerial.read();
    
    if(c == '\n') {
      parseTime(incomingData);
      
      // Forward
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
      slaveSerial.print(batteryVoltage, 2);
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

void parseTime(String data) {
  int colonPos = data.indexOf(':');
  int colonPos2 = data.indexOf(':', colonPos + 1);
  int colonPos3 = data.indexOf(':', colonPos2 + 1);
  int colonPos4 = data.indexOf(':', colonPos3 + 1);
  int colonPos5 = data.indexOf(':', colonPos4 + 1);
  int colonPos6 = data.indexOf(':', colonPos5 + 1);
  
  if(colonPos > 0) {
    hours = data.substring(0, colonPos).toInt();
    minutes = data.substring(colonPos + 1, colonPos2).toInt();
    seconds = data.substring(colonPos2 + 1, colonPos3).toInt();
    isPM = (data.substring(colonPos3 + 1, colonPos4).toInt() == 1);
    theme = data.substring(colonPos4 + 1, colonPos5).toInt();
    settingMode = data.substring(colonPos5 + 1, colonPos6).toInt();
    
    if(colonPos6 > 0) {
      batteryVoltage = data.substring(colonPos6 + 1).toFloat();
    }
  }
}

void drawDisplay() {
  display.clearBuffer();
  
  byte myDigit = minutes / 10;
  
  bool shouldShow = true;
  if(settingMode == 2 && (millis() / 400) % 2) shouldShow = false;
  
  if(shouldShow) {
    drawNixieDigit(2, 108, myDigit, theme);
  }
  
  drawOutline(theme);
  
  // ★ BATTERY GAUGE AT TOP ★
  drawBatteryGauge();
  
  // Ticking bar (right edge) - toggles every 0.5 seconds
  if((millis() / 500) % 2 == 0) {
    display.drawBox(62, 48, 2, 16);
  }
  
  // Connection lost
  if(millis() - lastReceive > 3000) {
    display.setFont(u8g2_font_helvB14_tr);
    display.drawStr(46, 14, "X");
  }
  
  display.sendBuffer();
}

void drawBatteryGauge() {
  // Calculate battery percentage (3.0V = 0%, 4.2V = 100%)
  int percentage = map(constrain(batteryVoltage * 100, 300, 420), 300, 420, 0, 100);
  
  // Draw gauge at top of screen
  display.setFont(u8g2_font_5x7_tr);
  
  // Percentage text
  char percentStr[5];
  if(percentage < 10) {
    percentStr[0] = ' ';
    percentStr[1] = '0' + percentage;
    percentStr[2] = '%';
    percentStr[3] = '\0';
  } else {
    percentStr[0] = '0' + (percentage / 10);
    percentStr[1] = '0' + (percentage % 10);
    percentStr[2] = '%';
    percentStr[3] = '\0';
  }
  display.drawStr(36, 7, percentStr);
  
  // Visual bar (left side)
  int barWidth = map(percentage, 0, 100, 0, 30);
  
  if(percentage > 20) {
    // Normal: solid bar
    display.drawBox(2, 2, barWidth, 5);
    display.drawFrame(2, 2, 30, 5);
  } else if(percentage > 10) {
    // Low: segmented bar
    for(int i = 0; i < barWidth; i += 3) {
      display.drawBox(2 + i, 2, 2, 5);
    }
    display.drawFrame(2, 2, 30, 5);
  } else {
    // Critical: flashing
    if((millis() / 500) % 2) {
      display.drawBox(2, 2, barWidth, 5);
    }
    display.drawFrame(2, 2, 30, 5);
  }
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
          display.drawBox(random(0, 64), random(18, 120), 2, 2);
        }
      }
      break;
    }
      
    case 2: {
      display.drawStr(x, y, str);
      int scanY = (millis() / 40) % 110 + 18;
      for(int i = 0; i < 64; i += 3) {
        display.drawPixel(i, scanY);
        display.drawPixel(i, (scanY + 30) % 110 + 18);
      }
      break;
    }
      
    case 3: {
      display.drawStr(x, y, str);
      for(int col = 0; col < 8; col++) {
        int dropY = ((millis() / 15) + col * 12) % 110 + 18;
        for(int trail = 0; trail < 3; trail++) {
          int py = dropY - (trail * 6);
          if(py >= 18 && py < 128) {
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
        int codeY = ((millis() / 20) + col * 15) % 110 + 18;
        for(int i = 0; i < 4; i++) {
          int cy = codeY - (i * 8);
          if(cy >= 18 && cy < 128 && random(0, 100) > 50) {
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
        drawBatteryGauge();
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
          display.drawPixel(random(0, 64), random(18, 128));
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
