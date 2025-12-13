#include <Arduino.h>
#include <P1AM.h>


enum MachineState {
  Waiting,
  ColorSensing,
  CountedMove,
  Eject
};
volatile MachineState currentState = Waiting;

// Modules
int modInput = 1;
int modOutput = 2;
int modAnalog = 3;

// Inputs
int pulse = 1;
int lbIn = 2;
int lbOut = 3;
int lbWhite = 4;
int lbRed = 5;
int lbBlue = 6;

// Outputs
int conv = 1;
int compressor = 2;
int ejectWhite = 3;
int ejectRed = 4;
int ejectBlue = 5;
int signalWhite = 6;
int signalRed = 7;
int signalBlue = 8;

// Analog Inputs
int color = 1;

// Vars
int colorValue = 10000;
int moveSteps = 0;
bool prevKeyState = false;
bool currentKeyState = false;
String eject = "None";

void setup() {
  while (!P1.init()) {
   delay(25);
  }
  Serial.begin(9600);
}

bool getPulseKey(){
  return P1.readDiscrete(modInput, pulse);
}

bool inputTriggered() {
  return !P1.readDiscrete(modInput, lbIn);
}

bool outputTriggered() {
  return !P1.readDiscrete(modInput, lbOut);
}

void toggleConveyor(bool state) {
  P1.writeDiscrete(state, modOutput, conv);
}

int readColor() {
  return P1.readAnalog(modAnalog, color);
}

void triggerEjector(String color) {
  int ejector = 0;
  if (color == "White") {
    ejector = ejectWhite;
  } else if (color == "Red") {
    ejector = ejectRed;
  } else if (color == "Blue") {
    ejector = ejectBlue;
  }
  P1.writeDiscrete(true, modOutput, ejector);
  delay(100);
  P1.writeDiscrete(false, modOutput, ejector);
}

void checkers(){
  if (!P1.readDiscrete(modInput, lbWhite)){
    P1.writeDiscrete(true, modOutput, signalWhite);
    Serial.println("White detected");
  }else{
    P1.writeDiscrete(false, modOutput, signalWhite);
  }
  if (!P1.readDiscrete(modInput, lbRed)){
    Serial.println("Red detected");
    P1.writeDiscrete(true, modOutput, signalRed);
  }else{
    P1.writeDiscrete(false, modOutput, signalRed);
  }
  if (!P1.readDiscrete(modInput, lbBlue)){
    P1.writeDiscrete(true, modOutput, signalBlue);
    Serial.println("Blue detected");
  }else{
    P1.writeDiscrete(false, modOutput, signalBlue);
  }
}

void loop() {
  switch (currentState) {
    case Waiting:
      if (inputTriggered()) {
        currentState = ColorSensing;
        toggleConveyor(true);
        colorValue = 10000;
      }
      break;

    case ColorSensing:
      colorValue = min(readColor(), colorValue);
      Serial.println(colorValue);

      if (outputTriggered()) {
        currentState = CountedMove;
        if (colorValue < 2500) {
          // White
          moveSteps = 3;
          eject = "White";
        } else if (colorValue < 5000) {
          // Red
          moveSteps = 7;
          eject = "Red";
        } else {
          // Blue
          moveSteps = 13;
          eject = "Blue";
        }
        P1.writeDiscrete(true, modOutput, compressor);
      }
      break;

    case CountedMove:
      currentKeyState = getPulseKey();
      if (currentKeyState && !prevKeyState) {
        moveSteps--;
      }
      prevKeyState = currentKeyState;
      if (moveSteps < 1) {
        currentState = Eject;
        toggleConveyor(false);
      }
      break;

    case Eject:
      Serial.println("Ejecting " + eject);
      triggerEjector(eject);
      eject = "None";
      P1.writeDiscrete(false, modOutput, compressor);
      currentState = Waiting;
      break;
  }
  checkers();
  delay(50);
}