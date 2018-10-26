// constants of progam
MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
MFRC522::Uid * uid;                 // tag ID
MFRC522::StatusCode status;         // status of operations
MFRC522::MIFARE_Key key;            // key to access sector

LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display

Led led(0, 0, 0);

const char *ssid = "Placasexpress-Vivo";
const char *password = "awdrgy#1";

const char *host = "rfidapi.azurewebsites.net";
const uint16_t port = 80;

RestClient http = RestClient(host);
String response = "";

const char * path_guid_req = "/data/guids.req";
const char * path_guid_tmp = "/data/guids.tmp";