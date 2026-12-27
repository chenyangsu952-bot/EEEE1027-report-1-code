#include <LiquidCrystal.h>
#include <Wire.h>
#include <math.h>
#include <stdlib.h>
#define CLIMB_L_SPEED 200 
#define CLIMB_R_SPEED 150 
#define SKIP_COUNT_BEFORE_CLIMB 8 
#define CLIMB_ANGLE_THRESHOLD 15.0 
#define CLIMB_CONFIRM_COUNT 3 

#define POST_CLIMB_DELAY_MS 1650
#define WAIT_TIME_MS 4000 
#define ROTATE_L_SPEED -255 
#define ROTATE_R_SPEED 100 
#define ROTATE_TARGET 360.0 
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
#define ENA 3
#define IN1 A1
#define IN2 A2
#define ENB 11
#define IN4 1
#define IN3 A3

enum SysState {
 STATE_CLIMB, 
 STATE_CLIMB_DELAY, 
 STATE_TOP_WAIT, 
 STATE_ROTATE, 
 STATE_FINISHED 
};

SysState sysState = STATE_CLIMB;
float xAngle = 0.0;
float gyroZ = 0.0;
int climbConfirmCount = 0;
unsigned long mpuReadCount = 0; 
unsigned long climbDelayStartTime = 0; 
unsigned long waitStartTime = 0; 
unsigned long rotateStartTime = 0; 
unsigned long lastGyroTime = 0; 
float rotationAngle = 0.0; 
unsigned long lastMpuRead = 0; 
void setup() {
 pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
 pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
 lcd.begin(16, 2);
 lcd.clear();
 lcd.setCursor(0, 0); lcd.print("29.1 degree");
 lcd.setCursor(0, 1); lcd.print(" ");

Wire.begin();
 Wire.beginTransmission(0x68); Wire.write(0x6B); Wire.write(0x00); Wire.
endTransmission(); delay(10);
 Wire.beginTransmission(0x68); Wire.write(0x1C); Wire.write(0x00); Wire.
endTransmission(); delay(10);
 Wire.beginTransmission(0x68); Wire.write(0x1B); Wire.write(0x00); Wire.
endTransmission(); delay(10);
}

void readMpu() {
 Wire.beginTransmission(0x68); Wire.write(0x3B);
 if (Wire.endTransmission(false) != 0) return;
 if (Wire.requestFrom(0x68, 14, true) != 14) return;
 int16_t ax = (Wire.read() << 8) | Wire.read();
 Wire.read(); Wire.read();
 int16_t az = (Wire.read() << 8) | Wire.read();
 Wire.read(); Wire.read(); Wire.read(); Wire.read(); Wire.read(); Wire.read();
 int16_t gz = (Wire.read() << 8) | Wire.read();
 float ax_g = ax / 16384.0;
 float az_g = az / 16384.0;
 
 xAngle = fabs(atan2(ax_g, az_g) * 180.0 / PI);
 gyroZ = gz / 131.0;
}
void setMotor(int leftSpeed, int rightSpeed) {
 if (leftSpeed > 0) { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); analogWrite
(ENA, leftSpeed); }
 else if (leftSpeed < 0) { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); 
analogWrite(ENA, -leftSpeed); }
 else { analogWrite(ENA, 0); }
 if (rightSpeed > 0) { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); 
analogWrite(ENB, rightSpeed); }
 else if (rightSpeed < 0) { digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); 
analogWrite(ENB, -rightSpeed); }
 else { analogWrite(ENB, 0); }
}
void loop() {
 unsigned long currentMillis = millis();
 if (currentMillis - lastMpuRead >= 50) {
 lastMpuRead = currentMillis;
 readMpu();
 mpuReadCount++;

if (sysState == STATE_ROTATE) {
 float dt = (currentMillis - lastGyroTime) / 1000.0;
 lastGyroTime = currentMillis;
 rotationAngle += gyroZ * dt; 
 }
 }
 switch (sysState) {
 
 
 case STATE_CLIMB:
 setMotor(CLIMB_L_SPEED, CLIMB_R_SPEED); 
 if (mpuReadCount <= SKIP_COUNT_BEFORE_CLIMB) break;
 if (xAngle > CLIMB_ANGLE_THRESHOLD) {
 climbConfirmCount++;
 if (climbConfirmCount >= CLIMB_CONFIRM_COUNT) {
 
 climbDelayStartTime = currentMillis;
 sysState = STATE_CLIMB_DELAY;
 }
 } else {
 climbConfirmCount = 0;
 }
 break;
 
 case STATE_CLIMB_DELAY:
 setMotor(CLIMB_L_SPEED, CLIMB_R_SPEED); 
 if (currentMillis - climbDelayStartTime >= POST_CLIMB_DELAY_MS) {
 
 setMotor(0, 0); 
 sysState = STATE_TOP_WAIT;
 waitStartTime = currentMillis; 
 }
 break;
 
 case STATE_TOP_WAIT:
 setMotor(0, 0);
 if (currentMillis - waitStartTime >= WAIT_TIME_MS) {
 sysState = STATE_ROTATE;
 rotationAngle = 0.0;
 lastGyroTime = currentMillis; 
 rotateStartTime = currentMillis; 
 }
 break;

 case STATE_ROTATE:
 setMotor(ROTATE_L_SPEED, ROTATE_R_SPEED);
 if (rotationAngle >= ROTATE_TARGET || 
(currentMillis - rotateStartTime >= 10000)) {
 setMotor(0, 0);
 sysState = STATE_FINISHED;
 }
 break;
 case STATE_FINISHED:
 setMotor(0, 0);
 break;
 }
}