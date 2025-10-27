#ifndef MOTOR_ENCODER_H
#define MOTOR_ENCODER_H
#endif

#include <Arduino.h>
#include <P1AM.h>

class MotorEncoder {
    private: 
        int modInput;
        int modOutput;
        int pinIn;
        int pinOut;
        //int pinEncoder;
        int pulseCount;
        bool prevState;
        int dir; // -1 for CW, 1 for CCW, 0 for stopped
        int pinLimitSwitchIn;
        int pinLimitSwitchOut;

    public:
        MotorEncoder(int mInput, int mOutput, int pCW, int pCCW/*, int pEncoder*/, int swIn, int swOut )
            : modInput(mInput), modOutput(mOutput), pinIn(pCW), pinOut(pCCW)/*, pinEncoder(pEncoder)*/, pulseCount(0), prevState(false), dir(0), pinLimitSwitchIn(swIn), pinLimitSwitchOut(swOut) {}

        void begin() {
            //instance = this;
        }

        void moveIn() {
            P1.writeDiscrete(true, modOutput, pinIn);
            P1.writeDiscrete(false, modOutput, pinOut);
            dir = -1;
        }

        void moveOut() {
            P1.writeDiscrete(false, modOutput, pinIn);
            P1.writeDiscrete(true, modOutput, pinOut);
            dir = 1;
        }

        void stop() {
            P1.writeDiscrete(false, modOutput, pinIn);
            P1.writeDiscrete(false, modOutput, pinOut);
            dir = 0;
        }

        void inPosition() {
            while (!P1.readDiscrete(modInput, pinLimitSwitchIn)) { 
                moveIn(); 
            }
            stop();
        }
/*
        void updatePulse(){
            bool currentState = P1.readDiscrete(modInput, pinEncoder);
            if (currentState && !prevState) {
                pulseCount += dir;
            }
            prevState = currentState;
        }
*/
        int GetPulseCount() {
            return pulseCount;
        }

        void zeroPulse() {
            pulseCount = 0; 
        }

        void Home() {
            while (!P1.readDiscrete(modInput, pinLimitSwitchOut)) { 
                moveOut(); 
            }
            stop();
            zeroPulse();
        }

        bool moveTo(int targetPos){
            //updatePulse();
            if (pulseCount < targetPos) {
                moveIn();
                return false;
            } else if (pulseCount > targetPos) {
                moveOut();
                return false;
            } else {
                stop();
                return true;
            }
            return false;
        }
};
