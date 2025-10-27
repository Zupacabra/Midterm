#include <Arduino.h>
#include <P1AM.h>
#include <motorEncoder.h>

int modInput = 1;
int modOutput = 2;
int modAnalogIn = 3;

//All Pins In
int RefB_Horiz = 1;
int LB_inside = 2;
int LB_outside = 3;
int RefB_Vert = 4;
int EncoderHoriz_pulse1 = 5;
int EncoderHoriz_pulse2 = 6;
int EncoderVert_pulse1 = 7;
int EncoderVert_pulse2 = 8;
int RefB_armFront = 9;
int RefB_armRear = 10;
int InputSig_robotArm = 11;
//All Pins Out
int ConvMotor_FWD = 1;
int ConvMotor_REV = 2;
int HorizMotor_rack = 3;
int HorizMotor_belt = 4;
int VertMotor_down = 5;
int VertMotor_up = 6;
int CantMotor_FWD = 7;
int CantMotor_REV = 8;
int OutputReady_robotArm = 13;

//vars
bool trays[3][3] = {
  {true, true, true},
  {true, true, true},
  {true, true, true}
};
int xSpace = 150; //distance between trays in x direction
int ySpace = 110;  //distance between trays in y direction
int xOffset = 198-6; //offset to first tray in x direction
int yOffset = 24; //offset to first tray in y direction
int dropX = 11-6;
int dropY = 210;
int horizPos = 0;
int vertPos = 0;
int horizBoxIdx = 0;
int vertBoxIdx = 0;

MotorEncoder horizMotor(modInput, modOutput, HorizMotor_rack, HorizMotor_belt, EncoderHoriz_pulse1, 0,             RefB_Horiz);
MotorEncoder vertMotor (modInput, modOutput, VertMotor_down,  VertMotor_up,    EncoderVert_pulse1,  0,             RefB_Vert);
MotorEncoder armMotor  (modInput, modOutput, CantMotor_FWD,   CantMotor_REV,   0,                   RefB_armFront, RefB_armRear);

void setup() {
  while (!P1.init()) {delay(25);} // Wait for setup to complete
  delay(1000);
  Serial.begin(9600);
  delay(1000);

  //Do setup here:
  armMotor.Home();
  horizMotor.Home();
  vertMotor.Home();

  //while(!horizMotor.moveTo(dropX)){}
  //while(!vertMotor.moveTo(dropY)){}
  
  // trays[0][0] = false;
  // trays[0][1] = false;
  // trays[0][2] = false;
  // trays[1][0] = false;
  // trays[1][1] = false;
  // trays[1][2] = false;
  // trays[2][0] = false; 
  // trays[2][1] = false;

}

void pickNextBox() {
  for (int i = 0; i <= 2; i++) {       // bottom → top
    for (int j = 2; j >= 0; j--) {     // right → left
      if (trays[i][j]) {
        vertBoxIdx = i;
        horizBoxIdx = j;
        goto found;
      }
    }
  }
  found:
    // Serial.print("Box Indices [r,c]: ");
    // Serial.print(vertBoxIdx);
    // Serial.print(", ");
    // Serial.println(horizBoxIdx);

    vertPos  = vertBoxIdx * ySpace + yOffset;        // top→bottom increases y
    horizPos = (2 - horizBoxIdx) * xSpace + xOffset; // right→left increases x
    // Serial.print("Moving to Position [y,x]: ");
    // Serial.print(vertPos);
    // Serial.print(", ");
    // Serial.println(horizPos);
}

bool grabNextBox(){
  bool xMoved = horizMotor.moveTo(horizPos);
  bool yMoved = vertMotor.moveTo(vertPos);
  // Serial.print("At Position [y,x]: ");
  // Serial.print(vertMotor.GetPulseCount());
  // Serial.print(", ");
  // Serial.println(horizMotor.GetPulseCount());

  if (xMoved && yMoved){
    armMotor.goOut();
    while (!vertMotor.moveTo(vertPos - 30) && !vertMotor.checkLimit2()){}
    if (vertMotor.checkLimit2()){vertMotor.zeroPulse();}
    armMotor.Home();
    horizMotor.Home();
    while(!horizMotor.moveTo(dropX)){}
    while(!vertMotor.moveTo(dropY-30)){}
    trays[vertBoxIdx][horizBoxIdx] = false;
    //pickNextBox();
    return true;
  }else{
    return false;
  }
  delay(100);
}


bool conveyorFWD(){
  if (P1.readDiscrete(modInput, LB_outside)){
    P1.writeDiscrete(true, modOutput, ConvMotor_FWD);
    P1.writeDiscrete(false, modOutput, ConvMotor_REV);
    return false;
  }else{
    P1.writeDiscrete(false, modOutput, ConvMotor_FWD);
    P1.writeDiscrete(false, modOutput, ConvMotor_REV);
    return true;
  }
}

bool conveyorREV(){
  if (P1.readDiscrete(modInput, LB_inside)){
    P1.writeDiscrete(false, modOutput, ConvMotor_FWD);
    P1.writeDiscrete(true, modOutput, ConvMotor_REV);
    return false;
  }else{
    P1.writeDiscrete(false, modOutput, ConvMotor_FWD);
    P1.writeDiscrete(false, modOutput, ConvMotor_REV);
    return true;
  }
}


bool loadBox(){
  Serial.println("Loading Box...");
  while (!grabNextBox()){}
  armMotor.goOut();
  while (!vertMotor.moveTo(dropY)){}
  while (!conveyorFWD()){}
  P1.writeDiscrete(true, modOutput, OutputReady_robotArm);
}


bool dropNextBox(){
  bool xMoved = horizMotor.moveTo(horizPos);
  bool yMoved = vertMotor.moveTo(vertPos-30) || vertMotor.checkLimit2();
  if (vertMotor.checkLimit2()){vertMotor.zeroPulse();}

  if (xMoved && yMoved){
    armMotor.goOut();
    while (!vertMotor.moveTo(vertPos)){}
    armMotor.Home();
    pickNextBox();
    loadBox();
    return true;
  }else{
    return false;
  }
}

void dropBox(){
  P1.writeDiscrete(false, modOutput, OutputReady_robotArm);
  Serial.println("Dropping Box...");
  while (!conveyorREV()){}
  while (!vertMotor.moveTo(dropY-30)){}
  armMotor.Home();
  while (!dropNextBox()){}

}

void loop() { //Horizon max motion: 500, Vertical max motion: 240
  static bool initialized = false;
  if (!initialized) {
    Serial.println("Starting Operation...");
    pickNextBox();
    loadBox();
    initialized = true;
  }
  if (P1.readDiscrete(modInput, InputSig_robotArm)) {
    dropBox();
  }
}