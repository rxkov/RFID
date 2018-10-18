#define FASTLED_ESP8266_RAW_PIN_ORDER
#define LED_PIN D3
#define NUM_LEDS 1
#define COLOR_ORDER RGB
#define RST_PIN D0 // Configurable, see typical pin layout above
#define SS_PIN D8  // Configurable, see typical pin layout above
#define BUZZ_PIN D0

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
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
CRGB led[NUM_LEDS];

const char *ssid = "Placasexpress-Vivo";
const char *password = "awdrgy#1";

const char *host = "rfidapi.azurewebsites.net";
const uint16_t port = 80;

WiFiClient wifi;

RestClient http = RestClient(host);
String response = "";

typedef struct tagHTTP
{
  char *path;   // url da api
  char *body;   // corpo da requisição
  char *cardId; // uid do cartão(tag)
} HTTP_REQUEST;

HTTP_REQUEST req;

void testRequest()
{
  http.setContentType("application/json");

  const char *body =
      "{\"IdEstacao\": \"46EB6B58-5D01-486B-B507-7FE01B2AB122\", \"IdTag\": \"B879B285-9CEA-4169-A63D-9FEED291E575\" }";

  int status = http.put("/api/v1/tags", body, &response);

  if (status == 200)
  {
    Serial.println("Response: " + response);
  }
  else
  {
    Serial.println("Error. Status: " + String(status));
    Serial.println("Response: " + response);
  }
  response = "";
}

void checkStatus(int status)
{
  if (status == OK)
  {
    Serial.println("Response: " + response);
  }
  else
  {
    Serial.println("Response status: " + String(status));
    Serial.println("Response error: " + response);
  }
}

void makeRequest(tagHTTP *request)
{
  http.setContentType("application/json");

  int status = http.put(
      request->path,
      request->body,
      &response);

  checkStatus(status);
}

void setup()
{
  Serial.begin(9600); // Initialize serial communications with the PC
  SPI.begin();        // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card
  FastLED.addLeds<NEOPIXEL, LED_PIN>(led, NUM_LEDS);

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

  Serial.println(F("Read personal data on a MIFARE PICC:")); //shows in serial that it is ready to read

  req.path = "/api/v1/tags";
  req.body = "{\"IdEstacao\": \"46EB6B58-5D01-486B-B507-7FE01B2AB122\", \"IdTag\": \"B879B285-9CEA-4169-A63D-9FEED291E575\" }";
}

void loop()
{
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

  if (content.substring(1) == "C3 CA 5A 24") //change UID of the card that you want to give access
  {
    Serial.println(" Access Granted ");
    led[0] = CRGB(0, 255, 0);
    FastLED.show();
    tone(BUZZ_PIN, 1000, 250);
    delay(250);
    tone(BUZZ_PIN, 3000, 250);
    makeRequest(&req);
    delay(1000);
  }
  else
  {
    Serial.println(" Access Denied ");
    led[0] = CRGB(255, 0, 0);
    FastLED.show();
    tone(BUZZ_PIN, 700, 1000);
    delay(1000);
  }
  
  led[0] = CRGB(0, 0, 255);
  FastLED.show();
  lcd.setCursor(0, 1);
  lcd.print("> Ready         ");
  delay(100);
}