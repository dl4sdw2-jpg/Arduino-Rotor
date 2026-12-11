#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

/* ================= PIN ASSIGNMENT ================= */
#define PIN_ENC_A 3
#define PIN_ENC_B 2
#define PIN_ENC_SW 4
#define PIN_BTN_LEFT 7
#define PIN_BTN_RIGHT 8
#define PIN_RELAY_DIR 22
#define PIN_RELAY_PWR 23

/* ================= EEPROM ================= */
const int EEPROM_ADDR_POS = 0;
const int EEPROM_ADDR_ROT_TIME = 4;   // Speicherplatz f�r rotationTimeMs

/* ================= DISPLAY ================= */
LiquidCrystal_I2C lcd(0x27, 16, 2);

/* ================= VARIABLES ================= */
float rotationTimeMs = 85100.0;
float msPerDegree = rotationTimeMs / 360.0;
float currentPos = 0.0;
float targetPos = 0.0;
bool moving = false;
bool manualMode = false;
int moveDir = 0;
unsigned long moveStartTime;
float moveStartPos;
volatile bool encoderChanged = false;

/* ================= MODES & TIMERS ================= */
bool isCalibrating = false;
bool settingRotationTime = false;
unsigned long calBtnTimer = 0;
unsigned long setupBtnTimer = 0;
String serialBuffer = "";

/* ================= ENCODER ISR ================= */
void isrEncoder() {
  static unsigned long last = 0;
  unsigned long now = micros();
  if (now - last < 3000) return;
  last = now;

  if (settingRotationTime) {
    // Einstellung der Rotationszeit in 0.5 Sekunden Schritten
    if (digitalRead(PIN_ENC_B) != digitalRead(PIN_ENC_A)) 
      rotationTimeMs += 500;
    else 
      rotationTimeMs -= 500;
    
    if (rotationTimeMs < 10000) rotationTimeMs = 10000;   // Minimum 10s
    if (rotationTimeMs > 300000) rotationTimeMs = 300000; // Maximum 300s
  } 
  else {
    // Normaler Betrieb - Zielposition �ndern
    if (digitalRead(PIN_ENC_B) != digitalRead(PIN_ENC_A)) targetPos += 1;
    else targetPos -= 1;
    if (targetPos >= 360) targetPos -= 360;
    if (targetPos < 0) targetPos += 360;
  }
  encoderChanged = true;
}

/* ================= MOTOR ================= */
void motorStop() {
  if (moving) {
    float delta = (millis() - moveStartTime) / msPerDegree;
    currentPos = moveStartPos + delta * moveDir;
    if (currentPos < 0) currentPos = 0;
    if (currentPos > 360) currentPos = 360;
    EEPROM.put(EEPROM_ADDR_POS, currentPos);
  }
  digitalWrite(PIN_RELAY_PWR, HIGH);
  digitalWrite(PIN_RELAY_DIR, HIGH);
  moving = false;
  moveDir = 0;
}

void motorStart(int dir) {
  if (moving && dir == moveDir) return;
  motorStop();
  delay(50);
  digitalWrite(PIN_RELAY_DIR, (dir > 0) ? LOW : HIGH);
  delay(50);
  digitalWrite(PIN_RELAY_PWR, LOW);
  moveDir = dir;
  moving = true;
  moveStartPos = currentPos;
  moveStartTime = millis();
}

/* ================= YAESU PROTOCOL + CONFIRMATION ================= */
void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (serialBuffer.length() > 0) {
        serialBuffer.toUpperCase();
       
        if (serialBuffer.startsWith("C")) {
          char out[10];
          sprintf(out, "+%04d", (int)currentPos);
          Serial.println(out);
        }
        else if (serialBuffer.startsWith("S")) {
          motorStop();
          char out[10];
          sprintf(out, "OK%03d", (int)currentPos);
          Serial.println(out);
        }
        else if (serialBuffer.startsWith("M")) {
          String val = serialBuffer.substring(1);
          float newTarget = val.toFloat();
          if (newTarget >= 0 && newTarget <= 360) {
            targetPos = newTarget;
            float diff = targetPos - currentPos;
            if (abs(diff) > 1) motorStart(diff > 0 ? 1 : -1);
           
            char out[10];
            sprintf(out, "OK%03d", (int)targetPos);
            Serial.println(out);
          }
        }
        serialBuffer = "";
      }
    } else {
      serialBuffer += c;
    }
  }
}

/* ================= ROTATION TIME SETUP ================= */
void enterRotationTimeSetup() {
  settingRotationTime = true;
  lcd.clear();
  updateRotationTimeDisplay();
}

void exitRotationTimeSetup() {
  settingRotationTime = false;
  msPerDegree = rotationTimeMs / 360.0;
  EEPROM.put(EEPROM_ADDR_ROT_TIME, rotationTimeMs);
  lcd.clear();
}

void updateRotationTimeDisplay() {
  lcd.setCursor(0, 0);
  lcd.print("ROTATION TIME");
  lcd.setCursor(0, 1);
  char buf[16];
  sprintf(buf, "%5.1f sec    ", rotationTimeMs / 1000.0);
  lcd.print(buf);
}

/* ================= CALIBRATION ================= */
void runCalibration() {
  isCalibrating = true;
  float initialPosBeforeCal = currentPos;
  
  auto showCal = [](const char* label, int sec) {
    lcd.setCursor(0, 1);
    char buf[16];
    sprintf(buf, "CAL %-5s %2ds ", label, sec);
    lcd.print(buf);
  };

  motorStart(1);
  for (int i = 90; i > 0; i--) { showCal("RIGHT", i); delay(1000); }
  motorStop();
  
  currentPos = 360.0;
  EEPROM.put(EEPROM_ADDR_POS, currentPos);
  
  for (int i = 5; i > 0; i--) { showCal("WAIT", i); delay(1000); }
  
  motorStart(-1);
  for (int i = 90; i > 0; i--) { showCal("LEFT", i); delay(1000); }
  motorStop();
  
  currentPos = 0.0;
  EEPROM.put(EEPROM_ADDR_POS, currentPos);
  
  targetPos = initialPosBeforeCal;
  float diff = targetPos - currentPos;
  if (abs(diff) > 1) {
    motorStart(diff > 0 ? 1 : -1);
    while (moving) {
      float delta = (millis() - moveStartTime) / msPerDegree;
      currentPos = moveStartPos + delta * moveDir;
      showCal("BACK", (int)(abs(targetPos - currentPos) * msPerDegree / 1000));
      if (digitalRead(PIN_BTN_LEFT) == LOW || digitalRead(PIN_BTN_RIGHT) == LOW) { 
        motorStop(); break; 
      }
      if ((moveDir == 1 && currentPos >= targetPos) || (moveDir == -1 && currentPos <= targetPos)) 
        motorStop();
      delay(50);
    }
  }
  isCalibrating = false;
  lcd.clear();
}

/* ================= STANDARD FUNCTIONS ================= */
void updatePosition() {
  if (!moving || isCalibrating || settingRotationTime) return;
  float delta = (millis() - moveStartTime) / msPerDegree;
  currentPos = moveStartPos + delta * moveDir;
  if (currentPos < 0) currentPos = 0;
  if (currentPos > 360) currentPos = 360;
}

void handleControls() {
  bool btnL = digitalRead(PIN_BTN_LEFT) == LOW;
  bool btnR = digitalRead(PIN_BTN_RIGHT) == LOW;
  bool sw = digitalRead(PIN_ENC_SW) == LOW;

  // 3-Button Setup: Links + Rechts + Encoder-Taster > 2s
  if (btnL && btnR && sw) {
    if (setupBtnTimer == 0) setupBtnTimer = millis();
    if (millis() - setupBtnTimer > 2000 && !settingRotationTime) {
      enterRotationTimeSetup();
      setupBtnTimer = 0;
      return;
    }
  } else {
    setupBtnTimer = 0;
  }

  if (settingRotationTime) {
    if (sw) {  // Encoder-Taster dr�cken = speichern & verlassen
      exitRotationTimeSetup();
    }
    return;
  }

  // Calibration (Links + Rechts > 3s)
  if (btnL && btnR && !sw) {
    if (calBtnTimer == 0) calBtnTimer = millis();
    if (millis() - calBtnTimer > 3000) { 
      runCalibration(); 
      calBtnTimer = 0; 
      return; 
    }
  } else calBtnTimer = 0;

  if (isCalibrating) return;

  // Manuelle Steuerung
  if (btnL || btnR) {
    manualMode = true;
    if (btnL && !btnR) motorStart(-1); 
    else if (btnR && !btnL) motorStart(1);
    return;
  }
  
  if (manualMode) { 
    motorStop(); 
    manualMode = false; 
  }
  
  // Encoder-Taster = Start Auto-Move
  static bool lastSW = HIGH;
  if (sw == LOW && lastSW == HIGH && !moving) {
    float diff = targetPos - currentPos;
    if (abs(diff) > 1) motorStart(diff > 0 ? 1 : -1);
  }
  lastSW = sw;
}

void handleAutoMove() {
  if (!moving || manualMode || isCalibrating || settingRotationTime) return;
  if (moveDir == 1 && currentPos >= targetPos) motorStop();
  if (moveDir == -1 && currentPos <= targetPos) motorStop();
}

void updateDisplay() {
  if (isCalibrating || settingRotationTime) return;
  
  static unsigned long last = 0;
  if (millis() - last < 250 && !encoderChanged) return;
  last = millis();
  encoderChanged = false;
  
  char buf[8];
  lcd.setCursor(0, 0);
  lcd.print("ACT ");
  sprintf(buf, "%3d%c", (int)currentPos, 223);
  lcd.print(buf);
  lcd.print(" ");
  
  lcd.setCursor(0, 1);
  if (moving && manualMode) { 
    if (moveDir > 0) lcd.print("--> "); 
    else lcd.print("<-- "); 
  }
  else if (moving) lcd.print("AUTO ");
  else lcd.print("SET ");
  
  sprintf(buf, "%3d%c", (int)targetPos, 223);
  lcd.print(buf);
  lcd.print(" ");
}

/* ================= SETUP & LOOP ================= */
void setup() {
  Serial.begin(1200);
  
  pinMode(PIN_RELAY_DIR, OUTPUT);
  pinMode(PIN_RELAY_PWR, OUTPUT);
  digitalWrite(PIN_RELAY_PWR, HIGH);
  
  // Rotation Time aus EEPROM laden
  EEPROM.get(EEPROM_ADDR_ROT_TIME, rotationTimeMs);
  if (isnan(rotationTimeMs) || rotationTimeMs < 10000 || rotationTimeMs > 300000) {
    rotationTimeMs = 85100.0;
    EEPROM.put(EEPROM_ADDR_ROT_TIME, rotationTimeMs);
  }
  msPerDegree = rotationTimeMs / 360.0;

  // Position aus EEPROM laden
  EEPROM.get(EEPROM_ADDR_POS, currentPos);
  if (isnan(currentPos) || currentPos < 0 || currentPos > 360) {
    currentPos = 0.0;
    EEPROM.put(EEPROM_ADDR_POS, currentPos);
  }
  
  targetPos = currentPos;
  
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
  pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
  
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), isrEncoder, CHANGE);
  
  lcd.init();
  lcd.backlight();
  lcd.print("HI3/DL4SDW V1.5");
  delay(1000);
  lcd.clear();
}

void loop() {
  handleSerial();
  handleControls();
  updatePosition();
  handleAutoMove();
  updateDisplay();
}
