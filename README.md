StudyTimer
=====

A simple Arduino sketch for a study timer!

Makes use of:
+ The Arduino Nano Every's RTC PIT for the seconds counting
+ Adafruit_SSD1306 to drive a small OLED
+ the segris font from https://poi.sn/blog/segris
+ Two buttons on pins 2 and 3 for `[Secondary]` and `[Main]` respectively

## Operation
There are four states:
+ Idle, where `[Main]` starts the timer and `[Secondary]` switches between durations
+ Running and paused, where `[Main]` (un/)pauses the timer and `[Secondary]` stops the timer
+ Alarm, which is reached after the timer expires, where either button returns to idle

When the timer is running, the colon will blink. When the alarm is set off, the whole screen will flash.

## TODO
I'd like to add a little border that starts out full and slowly rotates down like a timer
