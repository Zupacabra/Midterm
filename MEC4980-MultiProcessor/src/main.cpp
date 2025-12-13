#include <Arduino.h>
#include <P1AM.h>
#include <motorEncoder.h>

int modInput = 1;
int modOutput = 2;
int modAnalogIn = 3;

//All Pins In
int RefSwTT_suckPos = 1;
int RefSwTT_beltPos = 2;
int LB_conveyor = 3;
int RefSwTT_sawPos = 4;
int RefSwVAC_TTPos = 5;
int RefSwOF_in = 6;
int RefSwOF_out = 7;
int RefSwVAC_OFPos = 8;
int LB_kiln = 9;
//All Pins Out
int TTmotor_CW = 1;
int TTmotor_CCW = 2;
int ConvMotor_FWD = 3;
int SawMotor = 4;
int OFmotor_in = 5;
int OFmotor_out = 6;
int VACmotor_OF = 7;
int VACmotor_TT = 8;
int Lamp_kiln = 9;
int Compressor = 10;
int Valve_vac = 11;
int Valve_lower = 12;
int Valve_door = 13;
int Valve_feeder = 14;

MotorEncoder doorMotor(modInput, modOutput, OFmotor_in, OFmotor_out, RefSwOF_in, RefSwOF_out);


void moveVacMotor_OF(){
  while (!P1.readDiscrete(modInput, RefSwVAC_OFPos)) { 
    P1.writeDiscrete(true, modOutput, VACmotor_OF);
    P1.writeDiscrete(false, modOutput, VACmotor_TT);
  }
  P1.writeDiscrete(false, modOutput, VACmotor_OF);
  P1.writeDiscrete(false, modOutput, VACmotor_TT);
}

void moveVacMotor_TT(){
  while (!P1.readDiscrete(modInput, RefSwVAC_TTPos)) { 
    P1.writeDiscrete(false, modOutput, VACmotor_OF);
    P1.writeDiscrete(true, modOutput, VACmotor_TT);
  }
  P1.writeDiscrete(false, modOutput, VACmotor_OF);
  P1.writeDiscrete(false, modOutput, VACmotor_TT);
}

void moveTTmotor_suck(){
  while (!P1.readDiscrete(modInput, RefSwTT_suckPos)) { 
    P1.writeDiscrete(false, modOutput, TTmotor_CW);
    P1.writeDiscrete(true, modOutput, TTmotor_CCW);
  }
  P1.writeDiscrete(false, modOutput, TTmotor_CW);
  P1.writeDiscrete(false, modOutput, TTmotor_CCW);
}

void moveTTmotor_saw(){
  while (!P1.readDiscrete(modInput, RefSwTT_sawPos)) { 
    P1.writeDiscrete(true, modOutput, TTmotor_CW);
    P1.writeDiscrete(false, modOutput, TTmotor_CCW);
  }
  P1.writeDiscrete(false, modOutput, TTmotor_CW);
  P1.writeDiscrete(false, modOutput, TTmotor_CCW);
}

void moveTTmotor_belt(){
  while (!P1.readDiscrete(modInput, RefSwTT_beltPos)) { 
    P1.writeDiscrete(true, modOutput, TTmotor_CW);
    P1.writeDiscrete(false, modOutput, TTmotor_CCW);
  }
  P1.writeDiscrete(false, modOutput, TTmotor_CW);
  P1.writeDiscrete(false, modOutput, TTmotor_CCW);
}

void setup() {
  while (!P1.init()) {delay(25);} // Wait for setup to complete
  delay(1000);
  Serial.begin(9600);
  delay(1000);
  P1.writeDiscrete(true, modOutput, Compressor); // Turn on Compressor
  doorMotor.Home();
  moveVacMotor_TT();
}

void loop() {
  while (P1.readDiscrete(modInput, LB_kiln)){ // Kiln Light Barrier
    delay(50);
  }
  P1.writeDiscrete(true, modOutput, Valve_door); // Open door
  delay(250); 
  doorMotor.inPosition(); // Ensure piece is outside kiln
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_door); // Close door
  delay(250);
  P1.writeDiscrete(true, modOutput, Lamp_kiln); // Turn on Kiln Light
  delay(3000);
  P1.writeDiscrete(false, modOutput, Lamp_kiln); // Turn off Kiln Light
  delay(250);
  P1.writeDiscrete(true, modOutput, Valve_door); // Open door
  delay(250);
  doorMotor.Home(); // Move piece into kiln
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_door); // Close door
  delay(250);
  moveVacMotor_OF(); // Move vacuum to OF position
  delay(500);
  P1.writeDiscrete(true, modOutput, Valve_lower); // Lower vacuum feeder
  delay(250);
  P1.writeDiscrete(true, modOutput, Valve_vac); // suck
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_lower); // Raise vacuum feeder
  delay(750);
  moveTTmotor_suck(); // Move TT to suck position
  moveVacMotor_TT(); // Move vacuum to TT position
  delay(250);
  P1.writeDiscrete(true, modOutput, Valve_lower); // Lower vacuum feeder
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_vac); // stop suck
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_lower); // Raise vacuum feeder
  delay(500);
  moveTTmotor_saw(); // Move TT to saw position
  delay(250);
  P1.writeDiscrete(true, modOutput, SawMotor); // Start saw
  delay(5000); // Wait for saw to cut
  P1.writeDiscrete(false, modOutput, SawMotor); // Stop saw
  moveTTmotor_belt(); // Move TT to belt position
  delay(250);
  P1.writeDiscrete(true, modOutput, ConvMotor_FWD); // Start belt
  P1.writeDiscrete(true, modOutput, Valve_feeder); // Push feeder
  delay(250);
  P1.writeDiscrete(false, modOutput, Valve_feeder); // Stop feeder
  while (P1.readDiscrete(modInput, LB_conveyor)) { // Wait until piece is off belt
    delay(50);
  }
  delay(500);
  P1.writeDiscrete(false, modOutput, ConvMotor_FWD); // Stop belt
}
