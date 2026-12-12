// WRITTEN FOR THE ARDUINO NANO EVERY
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Fonts/segris16.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32

#define DEBOUNCE 8

#define MIN 60

#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define DEBUG(x) Serial.println(x)
// define DEBUG(x)

#define NUM_PRESETS 6
int presets[NUM_PRESETS] = {5*MIN, 10*MIN, 15*MIN, 30*MIN, 90*MIN, 120*MIN};

volatile int currentCount = 128;
volatile int debouncing = 0;
volatile int presetIndex = 2;

enum STATE {s_IDLE, s_RUN, s_PAUSE};
volatile STATE state = s_IDLE;

void B1_interrupt();
void B2_interrupt();

void setup() {
  Serial.begin(9600);
  delay(500);

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE); 
  display.setFont(&segris_1616pt7b);

  attachInterrupt(digitalPinToInterrupt(2), B1_interrupt, FALLING); // Falling edge at iPin
  attachInterrupt(digitalPinToInterrupt(3), B2_interrupt, FALLING); // Falling edge at iPin

  while (1 & RTC.PITSTATUS) {}
  RTC.PITCTRLA |= RTC_PERIOD_CYC1024_gc | 1; // Enable RTC PIT with 1024 cycle
  RTC.PITINTCTRL = 1; // Enable interrupts
  RTC.CLKSEL = RTC_CLKSEL_INT1K_gc; // Set clock to 1024 Hz

  drawScreen();

  Serial.println("Started!");
}

ISR(RTC_PIT_vect) {
  // This runs exactly once per second
  if (state == s_RUN) {
    currentCount--;
    DEBUG("DECR");
    if (currentCount == 0) {
      state = s_IDLE;
    }
  }
  drawScreen();
  RTC.PITINTFLAGS = 1; // reset interrupt
}

void B1_interrupt() {
  DEBUG("B1");
  if (!debouncing) {
    debouncing = DEBOUNCE;
    switch (state) {
      case s_IDLE:
        state = s_RUN;
        DEBUG("START");
        break;
      case s_RUN:
        state = s_PAUSE;
        DEBUG("PAUSE");
        break;
      case s_PAUSE:
        state = s_RUN;
        DEBUG("RUN");
        break;
    }
  }
  drawScreen();
}
void B2_interrupt() {
  DEBUG("B2");
  if (!debouncing) {
    debouncing = DEBOUNCE;
    switch (state) {
      case s_IDLE:
        presetIndex = (presetIndex + 1) % NUM_PRESETS;
        DEBUG("PRESET ROTATE");
        break;
      case s_RUN:
        state = s_IDLE;
        DEBUG("STOPPED");
        break;
      case s_PAUSE:
        state = s_IDLE;
        DEBUG("STOPPED");
        break;
    }
  }
  drawScreen();
}

void drawScreen() {
  static int val;
  val = (state == s_IDLE ? presets[presetIndex] : currentCount);
  display.clearDisplay();
  display.setCursor(0, SCREEN_HEIGHT);
  if (val / 60 < 10) {
    display.print(" ");
  }
  display.print(val / 60);
  display.print((state == s_RUN && currentCount % 2 == 1) ? ' ' : ':');
  if (val % 60 < 10) {
    display.print(0);
  }
  display.print(val % 60);
  display.println();
  display.display();
}

void loop() {
  delay(10);
  if (debouncing > 0) {
    debouncing--;
  }
}



















