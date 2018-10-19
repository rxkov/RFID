// nodemcu pins
#define RST_PIN D0 // Configurable, see typical pin layout above
#define SS_PIN D8  // Configurable, see typical pin layout above

// TONE
#define BUZZ_PIN D0

// HTTP
#define OK 200                                // status http 200 ok

// // TAG
// #define BUFFER_SIZE 18

#include "led.h"

// lib deps for this project
#include <SPI.h>
// #include "MFRC522.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// libs for Wifi and Http requests
#include "ESP8266WiFi.h"
#include <WiFiClient.h>
#include "RestClient.h"

#include "RFID.h"

// constants and objects global of progam
MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
// MFRC522::Uid * uid;                 // tag ID
// MFRC522::StatusCode status;         // status of operations
// MFRC522::MIFARE_Key key;            // key to access sector

LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display

RFID * rfid;
Led led(255, 0, 0);

const char *ssid = "Placasexpress-Vivo";
const char *password = "awdrgy#1";

const char *host = "rfidapi.azurewebsites.net";
const uint16_t port = 80;

WiFiClient wifi;

RestClient http = RestClient(host);
String response = "";