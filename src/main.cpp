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
  lcd.print("[-] Connected     ");
  // tone(BUZZ_PIN, 3000, 250);

  led.setColorBlue();
  delay(100);

  uid = &mfrc522.uid;
  for (byte i = 0; i < 6; i++) // default key
    key.keyByte[i] = 0xFF;


  const char * pathGuid = "/data/guids.req";
  if(!SPIFFS.begin())
    Serial.println(F("FILE begin error"));

  File f = SPIFFS.open(pathGuid, "w");
  
  // try requests with spiff data - TODO
  // write some GUIDs for test purpose
  if(f) {
    for(byte i = 0; i < 3; i++) {
        f.println("B879B285-9CEA-4169-A63D-9FEED291E575");
      }
      f.println("B879B285-9CEA-4169-A63D-9FEED291G575");
    f .close();
  }
  
  // read all lines of file and make request with it
  f = SPIFFS.open(pathGuid, "r");
  byte request_count = 1;
  String data = "";
  if(f) {
    while(f.available()) {
      data = f.readStringUntil('\n');

      if(!guid_is_valid(data)) {
        Serial.printf("Invalid GUID: %s\n", data.c_str());
        data = "";
        continue;
      }
      
      Serial.printf("[%d]", request_count++);
      Serial.println(data);

      if (!make_put_request(data))
        guid_stack.push(data);
      
      data = "";
    }
    f.close();
    if(SPIFFS.remove(pathGuid)) Serial.printf("%s removed\n.", pathGuid);
  }

  try_requests();
  Serial.println(F("Requests done."));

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
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) return;
  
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