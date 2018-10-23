#ifndef RFID_H_

#define RFID_H_

#define RST_PIN D0 // Configurable, see typical pin layout above
#define SS_PIN D8  // Configurable, see typical pin layout above

// TAG
#define BUFFER_SIZE 18
#include "MFRC522.h"

// MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
// MFRC522::Uid * uid;                 // tag ID
// MFRC522::StatusCode status;         // status of operations
// MFRC522::MIFARE_Key key;            // key to access sector

class RFID {
  public:
    RFID();
    void init();
    bool hasCardPresent();
    String getTagUID();
    String getTagGUID();
  
  private:
    MFRC522 _mfrc522;
    MFRC522::StatusCode _status;         // status of operations
    MFRC522::MIFARE_Key _key;            // key to access sector

    void stopCrypto();
    void readBytesFromBlock(byte blockAddr, byte * bufferGuid);
    void extractDataFromTag(byte * buffer);
};

#endif
