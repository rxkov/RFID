// lib deps for this project

#include "settings.h"

#include <stack>

#include <MFRC522.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// #include <FastLED.h>
#include "Led.h"

// libs for Wifi and Http requests
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include "RestClient.h"

#include "constants.h"