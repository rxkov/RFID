#include <Arduino.h>
#include <FS.h>
#include "functions.h"

void setup() {
  Serial.begin(9600); // Initialize serial communications with the PC
  SPI.begin();        // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card
  // FastLED.addLeds<NEOPIXEL, LED_PIN>(led, NUM_LEDS);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Connecting...");

  led.setColorRed();

  WiFi.begin(ssid, password);
  Serial.println();
  Serial.print("Connecting");
  while (!has_wifi_connection())
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  Serial.print("Connected, IP address: ");
  Serial.println(WiFi.localIP());

  lcd.setCursor(0, 1);
  delay(100);
  lcd.print("[-] Connected     ");
  // tone(BUZZ_PIN, 3000, 250);

  led.setColorBlue();

  uid = &mfrc522.uid;
  // default key
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  // starts SPIFFS
  if(!SPIFFS.begin())
    Serial.println(F("FILE begin error"));

  // try requests with spiff data - TODO
  // write some GUIDs for test purpose
  File f = SPIFFS.open(pathGuid, "w");
  if(f) {
    for(byte i = 0; i < 3; i++) {
        f.println("B879B285-9CEA-4169-A63D-9FEED291E575");
      }
      f.println("B879B285-9CEA-4169-A63D-9FEED291G575");
    f .close();
  }

  if(!make_request_with_stored_guids(pathGuid)) {
    Serial.println(F("File not exists"));
  }
  
  Serial.println(F("Waiting for card: ")); //shows in serial that it is ready to read
  led.turnOff();
}

void loop() {
  if(has_wifi_connection()) try_requests();
  
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D     ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Ready         ");
  
  // Look for new cards
  if (!has_card_present()) return;
  
  lcd.setCursor(0, 0);
  lcd.print("[!] Reading [@]");

  delay(100);

  String guid = getTagGuid();

  if(!guid_is_valid(guid)) {
    Serial.println("Invalid GUID!");
    lcd.setCursor(0, 1);
    lcd.print("[!] Invalid GUID");
    led.setColorRed(30, 3);
    delay(1000);
    return;
  } 
  
  show_tag_uid();
  delay(500);

  if(!make_put_request(guid)) {
    guid_stack.push(guid);
  } 

  delay(500);
}