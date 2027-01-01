#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include "BluetoothSerial.h"
#include <Preferences.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define DATA_PIN 23
#define CLK_PIN 18
#define CS_PIN 5

MD_Parola display(
  HARDWARE_TYPE,
  DATA_PIN,
  CLK_PIN,
  CS_PIN,
  MAX_DEVICES
);

BluetoothSerial SerialBT;
Preferences preferences;

String command = "";
String savedName = "V.S. BIRADAR";

int savedBrightness = 3;

void showText(const char *text) {
  display.displayClear();
  display.displayReset();

  display.displayText(
    text,
    PA_CENTER,
    80,
    1000,
    PA_SCROLL_LEFT,
    PA_SCROLL_LEFT
  );
}

void setup() {
  Serial.begin(115200);

  // Open permanent memory
  preferences.begin("matrix", false);

  // Load previously saved name and brightness
  savedName = preferences.getString(
    "name",
    "V.S. BIRADAR"
  );

  savedBrightness = preferences.getInt(
    "brightness",
    3
  );

  // Start Bluetooth
  SerialBT.begin("VOICE_MATRIX");

  // Start LED matrix
  display.begin();

  display.setIntensity(savedBrightness);
  display.displayClear();
  display.displayReset();

  // Show last saved name
  showText(savedName.c_str());

  Serial.println("Bluetooth started");
  Serial.println("Device: VOICE_MATRIX");
  Serial.println("Saved name: " + savedName);
  Serial.print("Saved brightness: ");
  Serial.println(savedBrightness);
}

void loop() {

  if (SerialBT.available()) {

    command = SerialBT.readStringUntil('\n');
    command.trim();

    if (command.length() == 0) {
      return;
    }

    String upperCommand = command;
    upperCommand.toUpperCase();

    Serial.print("Received: ");
    Serial.println(command);

    // -------------------------
    // BRIGHTNESS CONTROL: 0-15
    // -------------------------
    bool isNumber = true;

    for (unsigned int i = 0; i < command.length(); i++) {
      if (!isDigit(command[i])) {
        isNumber = false;
        break;
      }
    }

    if (isNumber && command.length() <= 2) {

      int brightness = command.toInt();

      if (brightness >= 0 && brightness <= 15) {

        savedBrightness = brightness;

        display.setIntensity(savedBrightness);

        // Save brightness permanently
        preferences.putInt(
          "brightness",
          savedBrightness
        );

        SerialBT.print("BRIGHTNESS SAVED: ");
        SerialBT.println(savedBrightness);
      }
      else {
        SerialBT.println("ERROR: ENTER 0 TO 15");
      }
    }

    // -------------------------
    // CLEAR DISPLAY
    // -------------------------
    else if (upperCommand == "CLEAR") {

      display.displayClear();
      display.displayReset();

      SerialBT.println("DISPLAY CLEARED");
    }

    // -------------------------
    // CHANGE AND SAVE NAME
    // -------------------------
    else {

      savedName = command;

      // Save the new name permanently
      preferences.putString(
        "name",
        savedName
      );

      showText(savedName.c_str());

      SerialBT.print("NAME SAVED: ");
      SerialBT.println(savedName);
    }
  }

  // Continue scrolling the text
  if (display.displayAnimate()) {
    display.displayReset();
  }
}
