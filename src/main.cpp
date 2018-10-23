#include <Arduino.h>
#include "functions.h"

void setup() {
  Serial.begin(9600); // Initialize serial communications with the PC
  SPI.begin();        // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card
  FastLED.addLeds<NEOPIXEL, LED_PIN>(led, NUM_LEDS);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Connecting...");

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
  lcd.print("[-] Connected     ");
  tone(BUZZ_PIN, 3000, 250);

  led[0] = CRGB(0, 0, 255);
  FastLED.show();

  uid = &mfrc522.uid;
  for (byte i = 0; i < 6; i++) // default key
    key.keyByte[i] = 0xFF;

  // try requests with spiff data - TODO

  Serial.println(F("Waiting for card: ")); //shows in serial that it is ready to read

}

void loop() {
  if(has_wifi_connection()) {
    try_requests();
  }
  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) return;
  
  show_tag_uid();

  String guid = getTagGuid();

  if(!guid_is_valid(guid)) {
    Serial.println("Invalid GUID!");
    return;
  } 

  if(has_wifi_connection()) {
    make_put_request(guid);
  } else {
    guid_stack.push(guid);
  }

  delay(500);
  
  led[0] = CRGB(0, 0, 0);
  FastLED.show();
  lcd.setCursor(0, 1);
  lcd.print("[-] Ready         ");
  delay(100);
}