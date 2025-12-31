#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED CONFIG ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------------- PINS ----------------
#define BTN1    2
#define BTN2    3
#define BUZZER  8

// ---------------- CONSTANTS ----------------
#define DEBOUNCE_DELAY   50
#define LONG_PRESS_TIME  3000
#define BUZZER_TIME      5000

// ---------------- VARIABLES ----------------
unsigned long secondMillis = 0;
unsigned long animMillis = 0;
unsigned long pressStart = 0;
unsigned long buzzerStart = 0;
unsigned long debounce1 = 0;
unsigned long debounce2 = 0;

bool lastBtn1 = HIGH;
bool lastBtn2 = HIGH;
bool btn1Handled = false;
bool btn2Handled = false;

bool timerRunning = false;
bool paused = false;
bool restartLock = false;
bool timeUpState = false;

int remainingSeconds = 0;
int startDots = 0;
int progressX = 0;
int timeUpShift = 0;

// ---------------- START SCREEN ----------------
void showStartScreen() {
  if (millis() - animMillis >= 300) {
    animMillis = millis();
    startDots = (startDots + 1) % 4;
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(20, 25);
  display.print("START");
  for (int i = 0; i < startDots; i++) display.print(".");
  display.display();
}

// ---------------- TIMER SCREEN ----------------
void showTimerScreen() {
  static unsigned long barMillis = 0;

  int min = remainingSeconds / 60;
  int sec = remainingSeconds % 60;

  if (millis() - barMillis >= 200) {
    barMillis = millis();
    progressX += 4;
    if (progressX > 104) progressX = 0;
  }

  display.clearDisplay();

  display.setTextSize(2);
  display.setCursor(20, 15);
  display.print(min);
  display.print(":");
  if (sec < 10) display.print("0");
  display.print(sec);

  display.drawRect(10, 50, 108, 8, SSD1306_WHITE);
  display.fillRect(12, 52, progressX, 4, SSD1306_WHITE);

  display.display();
}

// ---------------- TIME UP SCREEN ----------------
void showTimeUpScreen() {
  if (millis() - animMillis >= 200) {
    animMillis = millis();
    timeUpShift += 4;
    if (timeUpShift > 40) timeUpShift = 0;
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(15 + timeUpShift, 25);
  display.print("TIME UP");
  display.display();
}

// ---------------- SETUP ----------------
void setup() {
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  Serial.println("System Started");

  // ---- OLED FIX (IMPORTANT) ----
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
    while (1);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.display();
}

// ---------------- LOOP ----------------
void loop() {

  // -------- TIME UP STATE --------
  if (timeUpState) {
    showTimeUpScreen();

    if (millis() - buzzerStart >= BUZZER_TIME) {
      digitalWrite(BUZZER, LOW);
      timeUpState = false;
      Serial.println("Buzzer OFF → START");
    }
    return;
  }

  // -------- START SCREEN --------
  if (!timerRunning)
    showStartScreen();

  bool read1 = digitalRead(BTN1);
  bool read2 = digitalRead(BTN2);

  // -------- BTN1 DEBOUNCE --------
  if (read1 != lastBtn1) debounce1 = millis();
  if ((millis() - debounce1) > DEBOUNCE_DELAY) {
    if (!restartLock && read1 == LOW && !btn1Handled) {
      btn1Handled = true;
      Serial.println("BTN1 pressed");

      if (!timerRunning) {
        remainingSeconds = 50 * 60;
        timerRunning = true;
        paused = false;
        secondMillis = millis();
        progressX = 0;
      } else {
        paused = !paused;
      }
    }
  }
  if (read1 == HIGH) btn1Handled = false;
  lastBtn1 = read1;

  // -------- BTN2 DEBOUNCE --------
  if (read2 != lastBtn2) debounce2 = millis();
  if ((millis() - debounce2) > DEBOUNCE_DELAY) {
    if (!restartLock && read2 == LOW && !btn2Handled) {
      btn2Handled = true;
      Serial.println("BTN2 pressed");

      if (!timerRunning) {
        remainingSeconds = 10 * 60;
        timerRunning = true;
        paused = false;
        secondMillis = millis();
        progressX = 0;
      } else {
        paused = !paused;
      }
    }
  }
  if (read2 == HIGH) btn2Handled = false;
  lastBtn2 = read2;

  // -------- LONG PRESS --------
  if (read1 == LOW || read2 == LOW) {
    if (pressStart == 0) pressStart = millis();
    if (millis() - pressStart >= LONG_PRESS_TIME) {
      Serial.println("Long press → START");
      timerRunning = false;
      paused = false;
      restartLock = true;
      pressStart = 0;
    }
  } else {
    pressStart = 0;
  }

  // -------- RELEASE TO UNLOCK --------
  if (restartLock && read1 == HIGH && read2 == HIGH) {
    restartLock = false;
    Serial.println("Buttons released → Ready");
  }

  // -------- TIMER LOGIC --------
  if (timerRunning && !paused) {
    if (millis() - secondMillis >= 1000) {
      secondMillis = millis();
      remainingSeconds--;

      if (remainingSeconds <= 0) {
        timerRunning = false;
        digitalWrite(BUZZER, HIGH);
        buzzerStart = millis();
        timeUpState = true;
        timeUpShift = 0;
      }
    }
    showTimerScreen();
  }
}
