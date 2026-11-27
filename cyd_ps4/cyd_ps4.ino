#include <Bluepad32.h>

ControllerPtr myController;

void onConnectedController(ControllerPtr ctl) {
  myController = ctl;
}

void onDisconnectedController(ControllerPtr ctl) {
  if (myController == ctl) {
    myController = nullptr;
  }
}

void setup() {
  Serial.begin(9600); // Sends commands out of P1 TX pin to Arduino Uno RX
  BP32.setup(&onConnectedController, &onDisconnectedController);
}

void loop() {
  BP32.update();

  if (myController && myController->isConnected()) {
    int ly = myController->axisY();  // Left stick Up/Down (-512 to 512)
    int rx = myController->axisRX(); // Right stick Left/Right (-512 to 512)

    if (ly < -150) {
      Serial.write('F'); // Forward
    } else if (ly > 150) {
      Serial.write('B'); // Backward
    } else if (rx < -150) {
      Serial.write('L'); // Turn Left
    } else if (rx > 150) {
      Serial.write('R'); // Turn Right
    } else {
      Serial.write('S'); // Stop
    }
  } else {
    Serial.write('S');
  }

  delay(50);
}
