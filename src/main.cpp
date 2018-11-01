#include <Arduino.h>
#include <FS.h>
#include "functions.h"

void setup() {
  Serial.begin(9600); // Initialize serial communications with the PC
  SPI.begin();        // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Connecting...");

  led.setColorRed();

  WiFi.begin(ssid, password);
  Serial.println();
  Serial.print("[-] Connecting");
  while (!has_wifi_connection())
  {
    delay(500);
    Serial.print(".");
    led.setColorRed(30, 2);
  }
  Serial.println();

  Serial.print("[-] Connected, IP address: ");
  Serial.println(WiFi.localIP());

  lcd.setCursor(0, 1);
  lcd.print("[-] Connected     ");
  tone(BUZZ_PIN, 3000, 250);
  delay(100);

  uid = &mfrc522.uid;
  // default key
  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  // starts SPIFFS
  if(!SPIFFS.begin()) {
    Serial.println(F("FILE begin error"));
  }

  try_requests();

  Serial.println(F("[-] Waiting for card: ")); //shows in serial that it is ready to read
  led.turnOff();
  
}

void loop() {
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D     ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Ready         ");
  
  if(!has_card_present() && has_wifi_connection()) {
    try_requests();
    return;
  } 
  
  // Look for new cards
  // if (!has_card_present()) return;
  
  lcd.setCursor(0, 0);
  lcd.print("[!] Reading [@]");

  delay(100);

  String guid = getTagGuid();

  if(!guid_is_valid(guid)) {
    Serial.println("[!] Invalid GUID!");
    lcd.setCursor(0, 1);
    lcd.print("[!] Invalid GUID");
    led.setColorRed(30, 3);
    delay(100);
    return;
  } 
  
  show_tag_uid();
  delay(500);

  if(!make_put_request(guid)) {
    add_guid_to_file(path_guid_tmp, guid);
    led.setColorRed(30, 3);
  } 

  led.setColorGreen(30, 3);
}