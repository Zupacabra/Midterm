#include <Arduino.h>
#include <P1AM.h>
#include <motorEncoder.h>

int modInput = 1;
int modOutput = 2;
int modAnalogIn = 3;

//All Pins In
int RefB_vert = 1;
int RefB_horiz = 2;
int RefB_turn = 3;
int EncoderVert_pulse1 = 5;
int EncoderVert_pulse2 = 6;
int EncoderHoriz_pulse1 = 7;
int EncoderHoriz_pulse2 = 8;
int EncoderTurn_pulse1 = 9;
int EncoderTurn_pulse2 = 10;
int Color_white = 11;
int Color_blue = 13;
int Color_red = 12;
int InputSig_warehouse = 14;
//All Pins Out
int VertMotor_up = 1;
int VertMotor_down = 2;
int HorizMotor_REV = 3;
int HorizMotor_FWD = 4;
int TurnMotor_CW = 5;
int TurnMotor_CCW = 6;
int Compressor = 7;
int Vacuum = 8;
int OutputReady_warehouse = 9;

// Blue
int pickTurn_blue = 81;
int pickHoriz_blue = 145;
// Red
int pickTurn_red = 97;
int pickHoriz_red = 103;
// White
int pickTurn_white = 117;
int pickHoriz_white = 91;
// Drop
int dropTurn = 360;
int dropHoriz = 37;

MotorEncoder horizMotor(modInput, modOutput, HorizMotor_FWD, HorizMotor_REV, EncoderHoriz_pulse1, 0, RefB_horiz);
MotorEncoder vertMotor (modInput, modOutput, VertMotor_down, VertMotor_up,   EncoderVert_pulse1,  0, RefB_vert);
MotorEncoder turnMotor (modInput, modOutput, TurnMotor_CCW,  TurnMotor_CW,   EncoderTurn_pulse1,  0, RefB_turn);

void setup() {
  P1.writeDiscrete(false, modOutput, OutputReady_warehouse);
  while (!P1.init()) {delay(25);} // Wait for setup to complete
  delay(500);
  Serial.begin(9600);
  delay(500);

  P1.writeDiscrete(true, modOutput, Compressor);
  vertMotor.Home();
  horizMotor.Home();
  turnMotor.Home();
  delay(500);
}

void grabCyl_color(){
  while (!vertMotor.moveTo(208)){}
  delay(250);
  P1.writeDiscrete(true, modOutput, Vacuum);
  vertMotor.Home();
  horizMotor.Home();
}

void dropCyl_warehouse(){
  while (!horizMotor.moveTo(dropHoriz)){}
  while (!vertMotor.moveTo(22)){}
  P1.writeDiscrete(false, modOutput, Vacuum);
  vertMotor.Home();
  P1.writeDiscrete(true, modOutput, OutputReady_warehouse);
  turnMotor.Home();
  P1.writeDiscrete(false, modOutput, OutputReady_warehouse);

}

bool dropCyl(){
  bool movedTheta = turnMotor.moveTo(dropTurn);

  if (movedTheta){
    dropCyl_warehouse();
    P1.writeDiscrete(false, modOutput, Vacuum);
    return true;
  }else{
    return false;
  }
}

bool grabBlue(){
  bool movedX = horizMotor.moveTo(pickHoriz_blue);
  bool movedTheta = turnMotor.moveTo(pickTurn_blue);

  if (movedX && movedTheta){
    grabCyl_color();
    while (!dropCyl()){}
    return true;
  }
  return false;
}

bool grabWhite(){
  bool movedX = horizMotor.moveTo(pickHoriz_white);
  bool movedTheta = turnMotor.moveTo(pickTurn_white);

  if (movedX && movedTheta){
    grabCyl_color();
    while (!dropCyl()){}
    return true;
  }
  return false;
}

bool grabRed(){
  bool movedX = horizMotor.moveTo(pickHoriz_red);
  bool movedTheta = turnMotor.moveTo(pickTurn_red);

  if (movedX && movedTheta){
    grabCyl_color();
    while (!dropCyl()){}
    return true;
  }
  return false;
}

void printSignals() {
  static unsigned long lastPrint = 0;
  const unsigned long interval = 250; // ms

  unsigned long now = millis();

  if (now - lastPrint >= interval) {
    lastPrint = now;

    Serial.print("Blue signal:");
    Serial.println(P1.readDiscrete(modInput, Color_blue));

    Serial.print("Red signal:");
    Serial.println(P1.readDiscrete(modInput, Color_red));

    Serial.print("White signal:");
    Serial.println(P1.readDiscrete(modInput, Color_white));

    Serial.print("Warehouse signal:");
    Serial.println(P1.readDiscrete(modInput, InputSig_warehouse));

    Serial.println("-----------------------");
  }
}

void loop() {
  // static bool initialized = false;
  // if (!initialized) {
  //   Serial.println("Starting Operation...");
  //   while (!grabBlue()){}
  //   while (!grabRed()){}
  //   while (!grabWhite()){}
  //   initialized = true;
  // }

  printSignals();

  if (P1.readDiscrete(modInput, InputSig_warehouse)) {
    Serial.println("Warehouse yes");
    if (P1.readDiscrete(modInput, Color_blue)) {
      Serial.println("blue yes");
      while (!grabBlue()){}
    } else if (P1.readDiscrete(modInput, Color_red)) {
      while (!grabRed()){}
    } else if (P1.readDiscrete(modInput, Color_white)) {
      while (!grabWhite()){}
    }
  }

}