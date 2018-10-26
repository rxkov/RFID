// imperative functions for this project

#include "deps.h"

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
  delay(100);
  readBytesFromBlock(5, &buffer[16]);
  delay(100);
  readBytesFromBlock(4, &buffer[32]);
  delay(100);

  // Halt PICC - stop reading from tag
  mfrc522.PICC_HaltA();
  // Stop encryption on PCD - call this function when reading is stop
  mfrc522.PCD_StopCrypto1();
}

String getTagGuid() {
  byte buffer[64];
  String guid = "";

  extractDataFromTag(buffer);

  for(byte i = 0; i < 36; i++) 
    guid.concat(char(buffer[i]));

  return guid;
}

void show_response(int status) {
  Serial.printf("[-] Response status: %d\n", status);
  Serial.printf("[-] Response: %s\n", response.c_str());
  
  response = "";
}

bool status_is_ok(int status) {
  show_response(status);
    
  return status == OK;
}

bool make_put_request(String tagGuid) {
  const char * path = "/api/v1/tags";
  
  String json = "{\"IdEstacao\": \"46EB6B58-5D01-486B-B507-7FE01B2AB122\", \"IdTag\": \"";
  json.concat(tagGuid);
  json.concat("\"}");
  
  const char * body = json.c_str();

  Serial.printf("[-] Request with GUID: %s", tagGuid.c_str());

  http.setContentType("application/json");

  int status = http.put(
    path,
    body,
    &response
  );
  
  delay(1000);
  return status_is_ok(status);
}

bool has_wifi_connection() {
  return WiFi.status() == WL_CONNECTED;
}

void try_requests() {
  String guid = "";

  while(!guid_stack.empty()) {
    guid = guid_stack.top();
    
    if(!has_wifi_connection()) break;
    if(!make_put_request(guid)) continue;

    delay(500);
    guid_stack.pop();
  }

}

void show_tag_uid() {
  //Show UID on serial monitor
  Serial.println();
  Serial.print("UID tag :");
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
  led.setColorYellow();
  delay(50);
  led.turnOff();
}

bool guid_is_valid(String guid) {
  bool isValid = true;
  byte hypens[] = {8, 13, 18, 23};

  for(byte i = 0; i < 4; i++) {
    if(guid.charAt(hypens[i]) == '-')
      continue;
    return !isValid;
  }

  guid.replace("-", "");
  byte len = guid.length() -1;  // remove newline terminator

  const char * data = guid.c_str();

  for(byte i = 0; i < len; i++) {
    if(isHexadecimalDigit((int)data[i]))
        continue;

    return !isValid;
  }
  
  return isValid;
}

bool has_card_present() {
  return mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial();
}

// when file exists - read all lines and make request
bool make_request_with_stored_guids(const char * path) {
  if(SPIFFS.exists(path)) {
    File f = SPIFFS.open(path, "r");

    byte request_count = 1;
    String data = "";
    if(f) {
      while(f.available()) {
        data = f.readStringUntil('\n');

        if(!guid_is_valid(data)) {
          Serial.printf("[!] Invalid GUID: %s\n", data.c_str());
          data = "";
          continue;
        }

        Serial.printf(
          "[#] auto-request(%d) with GUID: %s\n", 
          request_count++, 
          data.c_str()
        );

        if (!make_put_request(data))
          guid_stack.push(data);
        
        data = "";
      }

      f.close();
      if(SPIFFS.remove(path)) Serial.printf("[!] File removed: \"%s\"\n", path);
      return true;
    }
    f.close();
  } // if
  return false;
}