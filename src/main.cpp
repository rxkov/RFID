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
  if(!SPIFFS.begin())
    Serial.println(F("FILE begin error"));

  if(!SPIFFS.exists(path_guid_req)) {
    File f = SPIFFS.open(path_guid_req, "w");

    if(f) {
      for(byte i = 0; i < 3; i++) {
          f.println("B879B285-9CEA-4169-A63D-9FEED291E575");
        }
        f.println("B879B285-9CEA-4169-A63D-9FEED291G575");
      f .close();
    }

    if(!make_auto_requests(path_guid_req)) {
      Serial.println(F("[!] File not exists"));
    }

  } else {
    if(SPIFFS.remove(path_guid_req)) 
      Serial.printf("[!] File removed: \"%s\"\n", path_guid_req);
  }
  
  Serial.println(F("[-] Waiting for card: ")); //shows in serial that it is ready to read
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
    Serial.println("[!] Invalid GUID!");
    lcd.setCursor(0, 1);
    lcd.print("[!] Invalid GUID");
    led.setColorRed(30, 3);
    delay(500);
    return;
  } 
  
  show_tag_uid();
  delay(500);

  if(!make_put_request(guid)) {
    // guid_stack.push(guid);
    add_guid(path_guid_tmp, guid.c_str());
  } 

  led.setColorGreen(30, 3);
}