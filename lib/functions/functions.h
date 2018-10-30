// imperative functions for this project

#include "deps.h"

String remove_endline(String guid) {
  if(guid.length() >= GUID_SIZE) 
    return guid.substring(0, GUID_SIZE);

  return guid;
}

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

  for(byte i = 0; i < GUID_SIZE; i++) 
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

bool make_put_request(String guid) {
  const char * path = "/api/v1/tags";
  
  String json = "{\"IdEstacao\": \"46EB6B58-5D01-486B-B507-7FE01B2AB122\", \"IdTag\": \"";
  json.concat(guid);
  json.concat("\"}");

  Serial.println("[-] Request JSON: " + json);
  
  const char * body = json.c_str();

  Serial.println("[-] Request with GUID: " + guid);

  http.setContentType("application/json");

  int status = http.put(
    path,
    body,
    &response
  );
  
  delay(500);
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
  byte len = guid.length();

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
void add_guid_to_file(const char * path, String guid) {
  const char * mode = SPIFFS.exists(path) ? "a" : "w";
  
  File f = SPIFFS.open(path, mode);

  guid = remove_endline(guid);
  
  if(f) {
    f.println(guid);
    Serial.println(
      "[+] " 
      + String(guid) 
      + " saved with '" 
      + String(mode) 
      + "' mode in " 
      + String(path) 
      + " file\n"
      );
  }
  
  f.close();
}

void move_files_tmp_to_req() {
  String guid = "";
  File f = SPIFFS.open(path_guid_tmp, "r");

  if(f) {
    while(f.available()) {
      guid = f.readStringUntil('\n');
      guid = remove_endline(guid);

      if(!guid_is_valid(guid)) {
        Serial.print("[!] Invalid GUID: ");
        Serial.println(guid);
        guid = "";
        continue;
      }

      add_guid_to_file(path_guid_req, guid);
      guid = "";
    }
  }

  f.close();
  if(SPIFFS.remove(path_guid_tmp)) {
    Serial.print("[!] File \"");
    Serial.print(path_guid_tmp);
    Serial.println("\" removed:");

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
        guid = remove_endline(guid);

        if(!guid_is_valid(guid)) {
          Serial.print("[!] Invalid GUID: ");
          Serial.println(guid);
          guid = "";
          continue;
        }

        Serial.print("[-] Auto-request(");
        Serial.print(String(request_count++));
        Serial.print(") with GUID: ");
        Serial.println(guid);

        if (!make_put_request(guid)) {
          add_guid_to_file(path_guid_tmp, guid);
        }
        
        guid = "";
      }

      f.close();
      if(SPIFFS.remove(path)) {
        Serial.print("[!] File \"");
        Serial.print(path);
        Serial.println("\" removed");
      }
      return true;
    }
    f.close();

  } // if exists
  return false;
}

/* verificar se o arq temp existe 
 * e armazenar tudo no arq de guids */
void try_requests() {
  
  if(SPIFFS.exists(path_guid_tmp)) {
    led.setColorYellow(30, 3);
    move_files_tmp_to_req();
    return;
  }

  if(SPIFFS.exists(path_guid_req)) {
    led.setColorYellow(30, 3);
    make_auto_requests(path_guid_req);
  }

}