#define FASTLED_ESP8266_RAW_PIN_ORDER
#define LED_PIN D3
#define NUM_LEDS 1
#define COLOR_ORDER RGB
#define RST_PIN D0 // Configurable, see typical pin layout above
#define SS_PIN D8  // Configurable, see typical pin layout above
#define BUZZ_PIN D0

#define BUFFER_SIZE 18

#include <Arduino.h>

#include <MFRC522.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#include <FastLED.h>

// libs for Wifi and Http requests
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include "RestClient.h"

#define OK 200 // status http 200 ok

MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
MFRC522::Uid * uid;                 // tag ID
MFRC522::StatusCode status;         // status of operations
MFRC522::MIFARE_Key key;            // key to access sector

LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
CRGB led[NUM_LEDS];

const char *ssid = "Placasexpress-Vivo";
const char *password = "awdrgy#1";

const char *host = "rfidapi.azurewebsites.net";
const uint16_t port = 80;

WiFiClient wifi;

RestClient http = RestClient(host);
String response = "";

void readBytesFromBlock(byte blockAddr, byte * bufferGuid) {
  byte buffer[BUFFER_SIZE];
  byte bufferSize = sizeof(buffer);
  byte trailerBlock = 7;

  // get data from sector 1
  // all authentications need to be done into 'trailerBlock' from whatever sector
  // Auth using Key A 
  status = mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    trailerBlock,
    &key,
    uid
  );

  if(status != MFRC522::STATUS_OK) {
    Serial.print(F("Auth fail: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  status = mfrc522.MIFARE_Read(
    blockAddr,
    buffer,
    &bufferSize
  );

  if(status != MFRC522::STATUS_OK) {
    Serial.print(F("Mifare read fail: "));
    Serial.println(mfrc522.GetStatusCodeName(status));
    return;
  }

  // show data
  for(byte i = 0; i < BUFFER_SIZE -2; i++) {
    // Serial.print(buffer[i] < HEX ? " 0" : " ");
    // Serial.print(String(buffer[i], HEX));
    bufferGuid[i] = buffer[i];
  }

}

void extractDataFromTag(byte * buffer) {
  readBytesFromBlock(6, buffer);
  readBytesFromBlock(5, &buffer[16]);
  readBytesFromBlock(4, &buffer[32]);

  // Halt PICC - stop reading from tag
  mfrc522.PICC_HaltA();
  // Stop encryption on PCD - call this function when reading is stop
  mfrc522.PCD_StopCrypto1();
}

String getTagGuid() {
  byte buffer[64];
  String guid = "";

  extractDataFromTag(buffer);

  Serial.println(F("Tag GUID: "));

  for(byte i = 0; i < 36; i++) 
    guid.concat(char(buffer[i]));

  return guid;
}


void checkStatus(int status) {
  if (status == OK)
  {
    Serial.println("Response: " + response);
    led[0] = CRGB(0, 255, 0);
    FastLED.show();
    delay(1000);
  }
  else
  {
    Serial.println("Response status: " + String(status));
    Serial.println("Response error: " + response);
    led[0] = CRGB(255, 0, 0);
    FastLED.show();
    delay(1000);
  }
  response = "";
}

void makeRequest(String tagGuid) {
  const char * path = "/api/v1/tags";
  
  String json = "{\"IdEstacao\": \"46EB6B58-5D01-486B-B507-7FE01B2AB122\", \"IdTag\": \"";
  json.concat(tagGuid);
  json.concat("\"}");
  
  Serial.println("Json->" + json);

  char body[json.length()];

  json.toCharArray(body, json.length() +1);

  http.setContentType("application/json");

  int status = http.put(
    path,
    body,
    &response
  );

  checkStatus(status);
}

void setup() {
  Serial.begin(9600); // Initialize serial communications with the PC
  SPI.begin();        // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card
  FastLED.addLeds<NEOPIXEL, LED_PIN>(led, NUM_LEDS);

  playMusicTone();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("> NodeMCU RFID");
  lcd.setCursor(0, 1);
  lcd.print("> Connecting...");

  led[0] = CRGB(255, 0, 0);
  FastLED.show();

  WiFi.begin(ssid, password);
  Serial.println();
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  Serial.print("Connected, IP address: ");
  Serial.println(WiFi.localIP());

  lcd.setCursor(0, 1);
  lcd.print("> Connected     ");
  tone(BUZZ_PIN, 3000, 250);

  // testar conexão com servidor
  // if (!wifi.connect(host, port))
  //   Serial.println("Sem conexão com servidor :(");
  // else
  //   Serial.println("Servidor conectado com sucesso");

  led[0] = CRGB(0, 0, 255);
  FastLED.show();

  uid = &mfrc522.uid;
  for (byte i = 0; i < 6; i++) // default key
    key.keyByte[i] = 0xFF;

  Serial.println(F("Waiting for card: ")); //shows in serial that it is ready to read
}

void loop() {
  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent())
  {
    return;
  }
  // Select one of the cards
  if (!mfrc522.PICC_ReadCardSerial())
  {
    return;
  }
  //Show UID on serial monitor
  Serial.println();
  Serial.print(" UID tag :");
  String content = "";

  for (byte i = 0; i < mfrc522.uid.size; i++)
  {
    Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " "));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }

  content.toUpperCase();
  lcd.setCursor(0, 1);
  lcd.print(content);
  Serial.println();

  tone(BUZZ_PIN, 700, 1000);

  makeRequest(getTagGuid());

  delay(1000);
  
  led[0] = CRGB(0, 0, 255);
  FastLED.show();
  lcd.setCursor(0, 1);
  lcd.print("> Ready         ");
  delay(100);
}