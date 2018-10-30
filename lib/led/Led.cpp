#include "Led.h"

Led::Led(byte r, byte g, byte b) {
  _r = r;
  _g = g;
  _b = b;
  
  FastLED.addLeds<NEOPIXEL, LED_PIN>(_led, NUM_LEDS);
}

void Led::turnOn() {
   _led[0] = CRGB(_r, _g, _b);
   FastLED.show();
}

void Led::setColor(byte r, byte g, byte b) {
  _r = r;
  _g = g;
  _b = b;
}

void Led::turnOff() {
  setColor(0, 0 , 0);
  turnOn();
}

void Led::setColorRed() {
  setColor(255, 0, 0);
  turnOn();
}

void Led::setColorRed(byte _delay, byte _repeat) {
  for(byte i = 0; i < _repeat; i++) {
    setColorRed();
    delay(_delay);
    turnOff();
    delay(_delay);
  }
}

void Led::setColorGreen() {
  setColor(0, 255, 0);
  turnOn();
}

void Led::setColorGreen(byte _delay, byte _repeat) {
  for(byte i = 0; i < _repeat; i++) {
    setColorGreen();
    delay(_delay);
    turnOff();
    delay(_delay);
  }
}

void Led::setColorBlue() {
  setColor(0, 0, 255);
  turnOn();
}

void Led::setColorYellow() {
	setColor(255, 175, 0);
	turnOn();
}

void Led::setColorYellow(byte _delay, byte _repeat) {
  for(byte i = 0; i < _repeat; i++) {
    setColorYellow();
    delay(_delay);
    turnOff();
    delay(_delay);
  }
}