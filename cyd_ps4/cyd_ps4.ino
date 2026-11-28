#include <Bluepad32.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
ControllerPtr myController = nullptr;

char lastCmd = 0;
bool lastConnected = false;
int lastLy = 999;
int lastRx = 999;

void onConnectedController(ControllerPtr ctl) {
  myController = ctl;
}

void onDisconnectedController(ControllerPtr ctl) {
  if (myController == ctl) {
    myController = nullptr;
  }
}

void sendCommand(char cmd) {
  // Send to BOTH CYD TX pins (GPIO 1 on P1 and GPIO 27 on CN1) at 9600 baud
  Serial.write(cmd);
  Serial2.write(cmd);
}

void updateScreen(bool connected, char cmd, int ly, int rx) {
  // Redraw connection banner only when connection state changes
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

  // Redraw big command box when command changes
  if (cmd != lastCmd) {
    lastCmd = cmd;
    tft.fillRect(0, 75, 320, 90, TFT_BLACK);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);

    if (cmd == 'F')      tft.drawString("CMD: FORWARD (F)", 18, 105, 4);
    else if (cmd == 'B') tft.drawString("CMD: BACKWARD (B)", 18, 105, 4);
    else if (cmd == 'L') tft.drawString("CMD: LEFT (L)", 18, 105, 4);
    else if (cmd == 'R') tft.drawString("CMD: RIGHT (R)", 18, 105, 4);
    else {
      tft.setTextColor(TFT_YELLOW, TFT_BLACK);
      tft.drawString("CMD: STOP (S)", 18, 105, 4);
    }
  }

  // Update stick numbers when moved
  if (abs(ly - lastLy) > 10 || abs(rx - lastRx) > 10) {
    lastLy = ly;
    lastRx = rx;
    tft.fillRect(0, 175, 320, 65, TFT_BLACK);
    tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    String info = "Left Stick Y: " + String(ly) + "   Right Stick X: " + String(rx);
    tft.drawString(info, 15, 195, 2);
  }
}

void setup() {
  // Turn ON CYD screen backlight (GPIO 21)
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Start UART on both GPIO 1 (P1) and GPIO 27 (CN1)
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, 22, 27);

  // Draw initial disconnected state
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
    ly = myController->axisY();   // Left Joystick Up/Down (-512 = Forward, +512 = Backward)
    rx = myController->axisRX();  // Right Joystick Left/Right (-512 = Left, +512 = Right)

    if (ly < -120) {
      cmd = 'F'; // Left joystick forward -> every wheel forward
    } else if (ly > 120) {
      cmd = 'B'; // Left joystick backward -> every wheel backward
    } else if (rx < -120) {
      cmd = 'L'; // Right joystick left -> turn left
    } else if (rx > 120) {
      cmd = 'R'; // Right joystick right -> turn right
    } else {
      cmd = 'S'; // Centered -> stop
    }
  }

  sendCommand(cmd);
  updateScreen(connected, cmd, ly, rx);
  delay(40);
}
