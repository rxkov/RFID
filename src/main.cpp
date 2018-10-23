#include <Arduino.h>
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
  tone(BUZZ_PIN, 3000, 250);

  led.setColorBlue();
  delay(100);

  uid = &mfrc522.uid;
  for (byte i = 0; i < 6; i++) // default key
    key.keyByte[i] = 0xFF;

  // try requests with spiff data - TODO
  guid_stack.push("B879B285-9CEA-4169-A63D-9FEED291E575");
  guid_stack.push("B879B285-9CEA-4169-A63D-9FEED291E575");
  guid_stack.push("B879B285-9CEA-4169-A63D-9FEED291E575");
  guid_stack.push("B879B285-9CEA-4169-A63D-9FEED291E575");
  guid_stack.push("B879B285-9CEA-4169-A63D-9FEED291E575");
  try_requests();
  Serial.println(F("Requests done."));

  Serial.println(F("Waiting for card: ")); //shows in serial that it is ready to read
  led.turnOff();
}

void loop() {
  if(has_wifi_connection()) try_requests();
  
  lcd.setCursor(0, 1);
  lcd.print("[-] Ready         ");
  
  // Look for new cards
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) return;
  
  delay(100);
  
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
  
}