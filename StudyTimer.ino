// WRITTEN FOR THE ARDUINO NANO EVERY
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Fonts/segris16.h"

// #define DEBUG(x) Serial.println(x)
#define DEBUG(x)

// Screen
#define SCREEN_ADDRESS 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Button
#define DEBOUNCE 3

// Timer
#define MIN 60
#define NUM_PRESETS 7
int presets[NUM_PRESETS] = {5*MIN, 10*MIN, 15*MIN, 30*MIN, 60*MIN, 90*MIN, 120*MIN};

// Current timer value (Or monotonically increasing for alarm flashing)
volatile int currentCount = 0;
// Debouncing timer
volatile int debouncing = 0;
// Current index into presets
volatile int presetIndex = 0;
// Flag to main loop to redraw the screen
volatile bool need_redraw = true;
// Current state
enum STATE {s_IDLE, s_RUN, s_PAUSE, s_ALARM};
volatile STATE state = s_IDLE;

void B1_interrupt();
void B2_interrupt();

void setup() {
  // Serial setup
  Serial.begin(9600);
  delay(500);

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  // Text setup
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE); 
  display.setFont(&segris_1616pt7b);

  // Register button interrupts
  attachInterrupt(digitalPinToInterrupt(3), B1_interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(2), B2_interrupt, FALLING);

  // Register timer interupt with RTC's PIT
  while (1 & RTC.PITSTATUS) {}
  RTC.PITCTRLA |= RTC_PERIOD_CYC32768_gc | 1; // Enable RTC PIT with 32768 cycle
  RTC.PITINTCTRL = 1; // Enable interrupts

  Serial.println("Started!");
}

ISR(RTC_PIT_vect) {
  // This runs exactly once per second
  // If we're running, increment the timer until 0, then alarm
  if (state == s_RUN) {
    currentCount--;
    if (currentCount == 0) {
      state = s_ALARM;
    }
  } else if (state == s_ALARM) {
    // Keep the counter running for blinking alarm
    currentCount++;
  }
    // Signal screen for redraw
  need_redraw = true;
  RTC.PITINTFLAGS = 1; // reset interrupt
}

void B1_interrupt() {
  DEBUG("B1");
  if (!debouncing) {
    debouncing = DEBOUNCE;
    switch (state) {
      case s_IDLE:
        // Hitting Load the starting time and start
        currentCount = presets[presetIndex];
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
      case s_ALARM:
        state = s_IDLE;
        DEBUG("SNOOZE")
        break;
    }
    // Signal screen for redraw
    need_redraw = true;
  }
}
void B2_interrupt() {
  DEBUG("B2");
  if (!debouncing) {
    debouncing = DEBOUNCE;
    switch (state) {
      case s_IDLE:
        // Increment the preset index mod NUM_PRESETS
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
      case s_ALARM:
        state = s_IDLE;
        DEBUG("SNOOZE")
        break;
    }
    // Signal screen for redraw
    need_redraw = true;
  }
}

void drawScreen() {
  static int val;
  switch (state) {
    case s_IDLE:
      // If we're in idle, display the selected preset
      val = presets[presetIndex];
      break;
    case s_RUN:
    case s_PAUSE:
      // If we're running or paused, show the current count
      val = currentCount;
      break;
    case s_ALARM:
      // If we're alarming, show 0
      val = 0;
      break;
  }
  display.clearDisplay();

  // Flash the screen if the alarm has gone off
  display.invertDisplay(state == s_ALARM && currentCount % 2 == 0);

  // Start at the left with the text baseline on the bottom
  display.setCursor(0, SCREEN_HEIGHT);

  // Minutes, space padded (In this font, three spaces make a normal character)
  if (val / 60 < 100) {
    display.print("   ");
  }
  if (val / 60 < 10) {
    display.print("   ");
  }
  display.print(val / 60);

  // Blinking colon
  display.print((state == s_RUN && currentCount % 2 == 1) ? ' ' : ':');

  // Seconds, zero padded
  if (val % 60 < 10) {
    display.print(0);
  }
  display.print(val % 60);
  display.println();
  display.display();
}

void loop() {
  delay(100);
  if (debouncing > 0) {
    debouncing--;
  }
  if (need_redraw) {
    drawScreen();
  }
}
