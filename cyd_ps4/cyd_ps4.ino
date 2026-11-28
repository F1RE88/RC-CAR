#include <Bluepad32.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
ControllerPtr myController = nullptr;

char lastCmd = 0;
bool lastConnected = false;
int lastLy = 999;
int lastRx = 999;

// Deadzone for stick
const int DEADZONE = 120;

void onConnectedController(ControllerPtr ctl) {
  myController = ctl;
  Serial.println("Controller connected");
}

void onDisconnectedController(ControllerPtr ctl) {
  if (myController == ctl) {
    myController = nullptr;
    Serial.println("Controller disconnected");
  }
}

void sendCommand(char cmd) {
  Serial.write(cmd);   // GPIO 1  (P1 header TX)
  Serial2.write(cmd);  // GPIO 27 (CN1 header TX)
}

void updateScreen(bool connected, char cmd, int ly, int rx) {
  // Connection banner
  if (connected != lastConnected) {
    lastConnected = connected;
    if (connected) {
      tft.fillRect(0, 0, 320, 65, TFT_DARKGREEN);
      tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
      tft.drawString("PS4: CONNECTED", 18, 20, 4);
    } else {
      tft.fillRect(0, 0, 320, 65, TFT_RED);
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawString("PS4: DISCONNECTED", 15, 12, 4);
      tft.drawString("Hold SHARE + PS to pair", 18, 42, 2);
    }
  }

  // Command box
  if (cmd != lastCmd) {
    lastCmd = cmd;
    tft.fillRect(0, 75, 320, 90, TFT_BLACK);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);

    if      (cmd == 'F') tft.drawString("CMD: FORWARD (F)",  18, 105, 4);
    else if (cmd == 'B') tft.drawString("CMD: BACKWARD (B)", 18, 105, 4);
    else if (cmd == 'L') tft.drawString("CMD: LEFT (L)",     18, 105, 4);
    else if (cmd == 'R') tft.drawString("CMD: RIGHT (R)",    18, 105, 4);
    else {
      tft.setTextColor(TFT_YELLOW, TFT_BLACK);
      tft.drawString("CMD: STOP (S)", 18, 105, 4);
    }
  }

  // Stick values
  if (abs(ly - lastLy) > 10 || abs(rx - lastRx) > 10) {
    lastLy = ly;
    lastRx = rx;
    tft.fillRect(0, 175, 320, 65, TFT_BLACK);
    tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    String info = "LY: " + String(ly) + "   RX: " + String(rx);
    tft.drawString(info, 15, 195, 2);
  }
}

void setup() {
  // Backlight
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // UARTs
  Serial.begin(9600);                          // P1 header (GPIO 1)
  Serial2.begin(9600, SERIAL_8N1, 22, 27);     // RX=22, TX=27 (CN1 header)

  lastConnected = true;
  updateScreen(false, 'S', 0, 0);

  BP32.setup(&onConnectedController, &onDisconnectedController);
}

void loop() {
  BP32.update();

  bool connected = (myController && myController->isConnected());
  char cmd = 'S';
  int ly = 0;
  int rx = 0;

  if (connected) {
    ly = myController->axisY();    // -512 = up (forward), +512 = down (back)
    rx = myController->axisRX();   // -512 = left, +512 = right

    if      (ly < -DEADZONE) cmd = 'F';
    else if (ly >  DEADZONE) cmd = 'B';
    else if (rx < -DEADZONE) cmd = 'L';
    else if (rx >  DEADZONE) cmd = 'R';
    else                     cmd = 'S';
  }

  sendCommand(cmd);
  updateScreen(connected, cmd, ly, rx);
  delay(40);
}
