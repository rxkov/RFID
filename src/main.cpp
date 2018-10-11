#include <Arduino.h>

#include <MFRC522.h>
#include <SPI.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FastLED.h>
#include <ESP8266WiFi.h>

#define FASTLED_ESP8266_RAW_PIN_ORDER
#define LED_PIN D3
#define NUM_LEDS 1
#define COLOR_ORDER RGB
#define RST_PIN D0 // Configurable, see typical pin layout above
#define SS_PIN D8  // Configurable, see typical pin layout above
#define BUZZ_PIN D0

MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
CRGB led[NUM_LEDS];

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

  led[0] = CRGB(255, 127, 0);
  FastLED.show();

  WiFi.begin("Placasexpress-Vivo", "awdrgy#1");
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

  led[0] = CRGB(0, 0, 255);
  FastLED.show();

  Serial.println(F("Read personal data on a MIFARE PICC:")); //shows in serial that it is ready to read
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
  delay(500);
}