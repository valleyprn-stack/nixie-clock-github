/*
 * ═══════════════════════════════════════════════════════════
 *          NANO 1 - MASTER (Hour Tens) - V5.1 FINAL
 * ═══════════════════════════════════════════════════════════
 * 
 * V5.1: EXACT V4 code, but dimming disabled by setting timeout to 24 hours
 * Dimming code stays intact (prevents boot crashes)
 * Battery good, RTC keeps time accurately now!
 * 
 * ═══════════════════════════════════════════════════════════
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <RTClib.h>

#define OLED_CS   4
#define OLED_DC   6
#define OLED_RST  10
#define BUTTON    2
#define SW_TX     8
#define VOLTAGE_PIN A0

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI display(U8G2_R3, OLED_CS, OLED_DC, OLED_RST);
SoftwareSerial slaveSerial(255, SW_TX);
RTC_DS3231 rtc;

byte hours = 12;
byte minutes = 0;
byte seconds = 0;
bool isPM = false;
unsigned long lastUpdate = 0;
unsigned long lastSync = 0;

bool buttonDown = false;
unsigned long buttonPressTime = 0;
byte settingMode = 0;
unsigned long lastBlink = 0;
bool blinkState = false;
bool holdTriggered = false;
bool switchTriggered = false;

byte theme = 0;

unsigned long lastActivity = 0;
bool isDimmed = false;
unsigned long lastThemeChange = 0;

float batteryVoltage = 3.7;
unsigned long lastVoltageRead = 0;
bool rtcPresent = false;

unsigned long lastSerialDebug = 0;
unsigned long loopCounter = 0;

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(VOLTAGE_PIN, INPUT);
  
  Serial.begin(9600);
  delay(1000);
  
  Serial.println(F("V5.1 START"));
  
  slaveSerial.begin(9600);
  
  display.begin();
  display.setContrast(255);
  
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
  for(int i = 0; i <= 1; i++) {
    display.clearBuffer();
    char str[2] = {'0' + i, '\0'};
    display.drawStr(2, 108, str);
    display.sendBuffer();
    delay(100);
  }
  
  Serial.println(F("Display OK"));
  
  // RTC check
  Serial.println(F("RTC check..."));
  Wire.begin();
  delay(100);
  
  rtcPresent = rtc.begin();
  
  if (rtcPresent) {
    Serial.println(F("RTC: YES"));
    
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    
    DateTime now = rtc.now();
    hours = now.hour();
    minutes = now.minute();
    seconds = now.second();
    isPM = (hours >= 12);
  } else {
    Serial.println(F("RTC: NO"));
  }
  
  readBatteryVoltage();
  
  lastActivity = millis();
  lastThemeChange = millis();
  lastUpdate = millis();
  
  Serial.println(F("READY!"));
  Serial.println(F(""));
}

void loop() {
  loopCounter++;
  
  handleButton();
  
  if(settingMode == 0 && millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    
    if(rtcPresent) {
      DateTime now = rtc.now();
      hours = now.hour();
      minutes = now.minute();
      seconds = now.second();
      isPM = (hours >= 12);
    } else {
      seconds++;
      
      if(seconds >= 60) {
        seconds = 0;
        minutes++;
        
        if(minutes >= 60) {
          minutes = 0;
          hours++;
          
          if(hours >= 24) {
            hours = 0;
          }
        }
      }
      
      isPM = (hours >= 12);
    }
  }
  
  if(millis() - lastVoltageRead >= 5000) {
    lastVoltageRead = millis();
    readBatteryVoltage();
  }
  
  if(millis() - lastSerialDebug >= 10000) {
    lastSerialDebug = millis();
    
    Serial.print(F("Loop:"));
    Serial.print(loopCounter);
    Serial.print(F(" T:"));
    
    byte displayHour = hours;
    if(displayHour == 0) displayHour = 12;
    if(displayHour > 12) displayHour -= 12;
    Serial.print(displayHour);
    Serial.print(F(":"));
    if(minutes < 10) Serial.print(F("0"));
    Serial.print(minutes);
    Serial.print(F(":"));
    if(seconds < 10) Serial.print(F("0"));
    Serial.print(seconds);
    Serial.print(isPM ? F("PM") : F("AM"));
    
    Serial.print(F(" V:"));
    Serial.print(batteryVoltage);
    
    Serial.print(F(" RTC:"));
    Serial.print(rtcPresent ? F("Y") : F("N"));
    
    Serial.print(F(" Th:"));
    Serial.println(theme);
    
    loopCounter = 0;
  }
  
  if(millis() - lastThemeChange >= 300000) {
    lastThemeChange = millis();
    theme = random(0, 11);
  }
  
  // V5.1: Dimming effectively disabled (24 hour timeout = 86400000ms)
  if(millis() - lastActivity >= 86400000) {
    if(!isDimmed) {
      isDimmed = true;
      display.setContrast(50);
    }
  } else {
    if(isDimmed) {
      isDimmed = false;
      display.setContrast(255);
    }
  }
  
  if(millis() - lastSync >= 1000) {
    lastSync = millis();
    sendTimeToNext();
  }
  
  if(settingMode > 0 && millis() - lastBlink >= 400) {
    lastBlink = millis();
    blinkState = !blinkState;
  }
  
  drawDisplay();
  delay(50);
}

void readBatteryVoltage() {
  int rawValue = analogRead(VOLTAGE_PIN);
  batteryVoltage = (rawValue / 1023.0) * 5.0 * 5.0;
  batteryVoltage = constrain(batteryVoltage, 3.0, 4.2);
}

void handleButton() {
  bool buttonPressed = !digitalRead(BUTTON);
  
  if(buttonPressed && !buttonDown) {
    buttonDown = true;
    buttonPressTime = millis();
    holdTriggered = false;
    switchTriggered = false;
    lastActivity = millis();
  }
  
  if(buttonDown && !switchTriggered && settingMode > 0) {
    unsigned long holdDuration = millis() - buttonPressTime;
    
    if(holdDuration >= 2500 && holdDuration < 5000) {
      if(settingMode == 1) settingMode = 2;
      else if(settingMode == 2) settingMode = 3;
      else if(settingMode == 3) settingMode = 4;
      else if(settingMode == 4) settingMode = 1;
      
      blinkState = false;
      switchTriggered = true;
    }
  }
  
  if(buttonDown && !holdTriggered) {
    unsigned long holdDuration = millis() - buttonPressTime;
    
    if(holdDuration >= 5000) {
      if(settingMode == 0) {
        settingMode = 1;
        blinkState = false;
      } else {
        settingMode = 0;
        if(rtcPresent) {
          rtc.adjust(DateTime(2025, 1, 1, hours, minutes, seconds));
        }
      }
      holdTriggered = true;
    }
  }
  
  if(!buttonPressed && buttonDown) {
    unsigned long pressDuration = millis() - buttonPressTime;
    buttonDown = false;
    
    if(!holdTriggered && !switchTriggered) {
      if(settingMode == 0) {
        if(pressDuration < 300) {
          theme = (theme + 1) % 11;
          lastThemeChange = millis();
        }
      }
      else if(settingMode == 1 && pressDuration < 300) {
        incrementHours();
      }
      else if(settingMode == 2 && pressDuration < 300) {
        minutes++;
        if(minutes >= 60) minutes = 0;
      }
      else if(settingMode == 3 && pressDuration < 300) {
        seconds++;
        if(seconds >= 60) seconds = 0;
      }
      else if(settingMode == 4 && pressDuration < 300) {
        isPM = !isPM;
        if(isPM && hours < 12) hours += 12;
        else if(!isPM && hours >= 12) hours -= 12;
      }
    }
  }
}

void incrementHours() {
  byte displayHour = hours;
  if(displayHour == 0) displayHour = 12;
  if(displayHour > 12) displayHour -= 12;
  
  displayHour++;
  if(displayHour > 12) displayHour = 1;
  
  if(isPM && displayHour != 12) {
    hours = displayHour + 12;
  } else if(!isPM && displayHour == 12) {
    hours = 0;
  } else {
    hours = displayHour;
  }
  
  seconds = 0;
}

void sendTimeToNext() {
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
}

void drawDisplay() {
  display.clearBuffer();
  
  byte displayHour = hours;
  if(displayHour == 0) displayHour = 12;
  if(displayHour > 12) displayHour -= 12;
  
  byte myDigit = displayHour / 10;
  
  bool shouldShow = true;
  if(settingMode == 1 && !blinkState) shouldShow = false;
  
  if(shouldShow) {
    drawNixieDigit(2, 108, myDigit, theme);
  }
  
  drawOutline(theme);
  
  display.setFont(u8g2_font_5x7_tr);
  char themeStr[3];
  if(theme < 10) {
    themeStr[0] = '0' + theme;
    themeStr[1] = '\0';
  } else {
    themeStr[0] = '1';
    themeStr[1] = '0';
    themeStr[2] = '\0';
  }
  display.drawStr(2, 127, themeStr);
  
  // Battery voltage
  char voltStr[6];
  dtostrf(batteryVoltage, 3, 1, voltStr);
  display.drawStr(36, 7, voltStr);
  display.drawStr(56, 7, "V");
  
  // RTC status
  if(rtcPresent) {
    display.drawStr(36, 127, "RTC");
  } else {
    display.drawStr(36, 127, "MAN");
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
      if(random(0, 100) > 92) {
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
