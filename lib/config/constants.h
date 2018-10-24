// constants of progam
MFRC522 mfrc522(SS_PIN, RST_PIN);   // Create MFRC522 instance
MFRC522::Uid * uid;                 // tag ID
MFRC522::StatusCode status;         // status of operations
MFRC522::MIFARE_Key key;            // key to access sector

LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
// CRGB led[NUM_LEDS];
Led led(0, 0, 0);

const char *ssid = "Placasexpress-Vivo";
const char *password = "awdrgy#1";

const char *host = "rfidapi.azurewebsites.net";
const uint16_t port = 80;

WiFiClient wifi;

RestClient http = RestClient(host);
String response = "";

std::stack<String> guid_stack;
const char * pathGuid = "/data/guids.req";