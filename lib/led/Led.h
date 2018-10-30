#ifndef LED_H_

#define LED_H_

#define FASTLED_ESP8266_RAW_PIN_ORDER

#define NUM_LEDS 1
#define LED_PIN D3

#define COLOR_ORDER RGB

#include "FastLED.h"

class Led {
  public:
    Led(byte r, byte g, byte b);
    void turnOn();
    void turnOff();
    void setColor(byte r, byte g, byte b);
    void setColorRed();
    void setColorRed(byte _delay, byte _repeat);
    void setColorGreen();
    void setColorGreen(byte _delay, byte _repeat);
    void setColorBlue();
		void setColorYellow();
    void setColorYellow(byte _delay, byte _repeat);

    CRGB _led[NUM_LEDS];
  private:
    byte _r, _g, _b = 0;

};

#endif
