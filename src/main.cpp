#include <Arduino.h>
#include "settings.h"

// void readBytesFromBlock(byte blockAddr, byte * bufferGuid) {
//   byte buffer[BUFFER_SIZE];
//   byte bufferSize = sizeof(buffer);
//   byte trailerBlock = 7;

//   // get data from sector 1
//   // all authentications need to be done into 'trailerBlock' from whatever sector
//   // Auth using Key A 
//   status = mfrc522.PCD_Authenticate(
//     MFRC522::PICC_CMD_MF_AUTH_KEY_A,
//     trailerBlock,
//     &key,
//     uid
//   );

//   if(status != MFRC522::STATUS_OK) {
//     Serial.print(F("Auth fail: "));
//     Serial.println(mfrc522.GetStatusCodeName(status));
//     return;
//   }

//   status = mfrc522.MIFARE_Read(
//     blockAddr,
//     buffer,
//     &bufferSize
//   );

//   if(status != MFRC522::STATUS_OK) {
//     Serial.print(F("Mifare read fail: "));
//     Serial.println(mfrc522.GetStatusCodeName(status));
//     return;
//   }

//   // show data
//   for(byte i = 0; i < BUFFER_SIZE -2; i++) {
//     // Serial.print(buffer[i] < HEX ? " 0" : " ");
//     // Serial.print(String(buffer[i], HEX));
//     bufferGuid[i] = buffer[i];
//   }

// }

// void extractDataFromTag(byte * buffer) {
//   readBytesFromBlock(6, buffer);
//   readBytesFromBlock(5, &buffer[16]);
//   readBytesFromBlock(4, &buffer[32]);

//   // Halt PICC - stop reading from tag
//   mfrc522.PICC_HaltA();
//   // Stop encryption on PCD - call this function when reading is stop
//   mfrc522.PCD_StopCrypto1();
// }

// String getTagGuid() {
//   byte buffer[64];
//   String guid = "";

//   extractDataFromTag(buffer);

//   Serial.println(F("Tag GUID: "));

//   for(byte i = 0; i < 36; i++) 
//     guid.concat(char(buffer[i]));

//   return guid;
// }

void checkStatus(int status) {
  if (status == OK)
  {
    Serial.println("Response status: " + String(status));
    Serial.println("Response: " + response);
    led.setColorGreen();
    delay(1000);
  }
  else 
  {
    Serial.println("Response status: " + String(status));
    Serial.println("Response error: " + response);
    led.setColorRed();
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
  // mfrc522.PCD_Init(); // Init MFRC522 card
  rfid.init();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("[-] R F I D ");
  lcd.setCursor(0, 1);
  lcd.print("[-] Connecting...");

  led.turnOn();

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

  // testar conexão com servidor
  // if (!wifi.connect(host, port))
  //   Serial.println("Sem conexão com servidor :(");
  // else
  //   Serial.println("Servidor conectado com sucesso");

  led.setColorBlue();

  // uid = &mfrc522.uid;
  // for (byte i = 0; i < 6; i++) // default key
  //   key.keyByte[i] = 0xFF;

  Serial.println(F("Waiting for card: "));       //shows in serial that it is ready to read
}
String content = "";
void loop() {
  if(!rfid.hasCardPresent()) return;

  //Show UID on serial monitor
  Serial.println();
  Serial.print(" UID tag :");

  content = rfid.getTagUID();
  Serial.println(content);

  content.toUpperCase();
  lcd.setCursor(0, 1);
  // lcd.print(content);
  Serial.println();

  tone(BUZZ_PIN, 700, 1000);

  // makeRequest(rfid.getTagGUID());

  delay(1000);
  
  led.turnOff();

  lcd.setCursor(0, 1);
  lcd.print("[-] Ready         ");
  delay(100);
}