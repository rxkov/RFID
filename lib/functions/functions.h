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
  Serial.printf(
    "[-] Response: %s\n", 
    response.length() != 0 
      ? response.c_str()
      : "void"
  );
  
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

  Serial.printf("[-] Request with GUID: %s\n", tagGuid.c_str());

  http.setContentType("application/json");

  int status = http.put(
    path,
    body,
    &response
  );
  
  delay(50);
  return status_is_ok(status);
}

bool has_wifi_connection() {
  return WiFi.status() == WL_CONNECTED;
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

/*******************************************************
  * Verifica se arquivo tmp existe
  * se nao existir criar um
  * se existir, adicionar no final do arquivo cada guid. 
  * ***************************************************/
void add_guid(const char * path, const char * guid) {
  const char * mode = SPIFFS.exists(path) ? "a" : "w";
  
  File f = SPIFFS.open(path, mode);

  if(f) {
    f.println(guid);
    Serial.printf("[+] %s saved with %s mode\n", guid, mode);
  }
  
  f.close();
}

void move_files_tmp_to_req() {
  String guid = "";
  File f = SPIFFS.open(path_guid_tmp, "r");

  if(f) {
    while(f.available()) {
      guid = f.readStringUntil('\n');
        
      if(!guid_is_valid(guid)) {
        Serial.printf("[!] Invalid GUID: %s\n", guid.c_str());
        guid = "";
        continue;
      }

      add_guid(path_guid_req, guid.c_str());
      guid = "";
    }
  }

  f.close();
  if(SPIFFS.remove(path_guid_tmp)) 
    Serial.printf("[!] File removed: \"%s\"\n", path_guid_tmp);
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

bool has_card_present() {
  return mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial();
}

// when file exists - read all lines and make request
bool make_auto_requests(const char * path) {
  if(SPIFFS.exists(path)) {
    File f = SPIFFS.open(path, "r");

    byte request_count = 1;
    String guid = "";
    if(f) {
      while(f.available()) {
        guid = f.readStringUntil('\n');

        if(!guid_is_valid(guid)) {
          Serial.printf("[!] Invalid GUID: %s\n", guid.c_str());
          guid = "";
          continue;
        }

        Serial.printf(
          "[#] auto-request(%d) with GUID: %s\n", 
          request_count++, 
          guid.c_str()
        );

        if (!make_put_request(guid)) {
          add_guid(path_guid_tmp, guid.c_str());
          // guid_stack.push(guid);
        }
        
        guid = "";
      }

      f.close();
      if(SPIFFS.remove(path)) Serial.printf("[!] File removed: \"%s\"\n", path);
      return true;
    }
    f.close();
  } // if
  return false;
}

/* verificar se o arq temp existe 
 * e armazenar tudo no arq de guids */
void try_requests() {
  
  if(SPIFFS.exists(path_guid_tmp)) {
    move_files_tmp_to_req(); 
    return;
  }

  if(SPIFFS.exists(path_guid_req)) {
    make_auto_requests(path_guid_req);
  }

}