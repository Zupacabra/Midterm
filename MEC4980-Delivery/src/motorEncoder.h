#ifndef MOTOR_ENCODER_H
#define MOTOR_ENCODER_H
#endif

#include <Arduino.h>
#include <P1AM.h>

class MotorEncoder {
    private: 
        int modInput;
        int modOutput;
        int pinFWD;
        int pinREV;
        int pinEncoder;
        int pulseCount;
        bool prevState;
        int dir; // -1 for CW, 1 for CCW, 0 for stopped
        int pinLimitSwitch1; //FWD
        int pinLimitSwitch2; //REV

    public:
        MotorEncoder(int mInput, int mOutput, int pFWD, int pREV, int pEncoder, int sw1, int sw2)
            : modInput(mInput), modOutput(mOutput), pinFWD(pFWD), pinREV(pREV), pinEncoder(pEncoder), pulseCount(0), prevState(false), dir(0), pinLimitSwitch1(sw1), pinLimitSwitch2(sw2) {}

        void begin() {
            //instance = this;
        }

        void moveFWD() {
            P1.writeDiscrete(true, modOutput, pinFWD);
            P1.writeDiscrete(false, modOutput, pinREV);
            dir = 1;
        }

        void moveREV() {
            P1.writeDiscrete(false, modOutput, pinFWD);
            P1.writeDiscrete(true, modOutput, pinREV);
            dir = -1;
        }

        void stop() {
            P1.writeDiscrete(false, modOutput, pinFWD);
            P1.writeDiscrete(false, modOutput, pinREV);
            dir = 0;
        }

        void updatePulse(){
            bool currentState = P1.readDiscrete(modInput, pinEncoder);
            if (currentState && !prevState) {
                pulseCount += dir;
            }
            prevState = currentState;
        }

        int GetPulseCount() {
            return pulseCount;
        }

        void zeroPulse() {
            pulseCount = 0; 
        }

        bool checkLimit1() {
            return P1.readDiscrete(modInput, pinLimitSwitch1);
        }

        bool checkLimit2() {
            return P1.readDiscrete(modInput, pinLimitSwitch2);
        }

        void Home() {
            while (!checkLimit2()) { 
                moveREV(); 
            }
            stop();
            zeroPulse();
        }

        void goOut(){
            while (!checkLimit1()) { 
                moveFWD(); 
            }
            stop();
            zeroPulse();
        }

        bool moveTo(int targetPos) {
            updatePulse();

            if (pulseCount < targetPos) {
                moveFWD();
                return false;
            } else if (pulseCount > targetPos) {
                moveREV();
                return false;
            } else {
                stop();
                return true;
            }
        }
};
