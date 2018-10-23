#include "RFID.h"

RFID::RFID() {
  _mfrc522 = MFRC522(SS_PIN, RST_PIN);   // Create MFRC522 instance
}

void RFID::init() {
  _mfrc522.PCD_Init();

  for (byte i = 0; i < 6; i++) 
    _key.keyByte[i] = 0xFF;      // default key
}

bool RFID::hasCardPresent() {
  return _mfrc522.PICC_IsNewCardPresent() || _mfrc522.PICC_ReadCardSerial();
}

String RFID::getTagUID() {
  String tagUID = "";

  for (byte i = 0; i < _mfrc522.uid.size; i++)
  {
    Serial.print(_mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(_mfrc522.uid.uidByte[i], HEX);
    tagUID += String(_mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
    tagUID += String(_mfrc522.uid.uidByte[i], HEX);
  }

  return tagUID;
}

String RFID::getTagGUID() {
  byte buffer[64] = {0};
  String tagGuid = "";

  extractDataFromTag(buffer);

  for(byte i = 0; i < 36; i++) 
    tagGuid.concat(char(buffer[i]));

  return tagGuid;
}

void RFID::stopCrypto() {
  // Halt PICC - stop reading from tag
  _mfrc522.PICC_HaltA();
  // Stop encryption on PCD - call this function when reading is stop
  _mfrc522.PCD_StopCrypto1();
}

void RFID::readBytesFromBlock(byte blockAddr, byte * bufferGuid) {
  byte buffer[BUFFER_SIZE];
  byte bufferSize = sizeof(buffer);
  byte trailerBlock = 7;

  // get data from sector 1
  // all authentications need to be done into 'trailerBlock' from whatever sector
  // Auth using Key A 
  _status = _mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    trailerBlock,
    &_key,
    &_mfrc522.uid
  );

  if(_status != MFRC522::STATUS_OK) {
    Serial.print(F("Auth fail: "));
    Serial.println(_mfrc522.GetStatusCodeName(_status));
    return;
  }

  _status = _mfrc522.MIFARE_Read(
    blockAddr,
    buffer,
    &bufferSize
  );

  if(_status != MFRC522::STATUS_OK) {
    Serial.print(F("Mifare read fail: "));
    Serial.println(_mfrc522.GetStatusCodeName(_status));
    return;
  }

  // show data
  for(byte i = 0; i < BUFFER_SIZE -2; i++) {
    // Serial.print(buffer[i] < HEX ? " 0" : " ");
    // Serial.print(String(buffer[i], HEX));
    bufferGuid[i] = buffer[i];
  }
}

void RFID::extractDataFromTag(byte * buffer) {
  readBytesFromBlock(6, buffer);
  readBytesFromBlock(5, &buffer[16]);
  readBytesFromBlock(4, &buffer[32]);

  stopCrypto();
}

