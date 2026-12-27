#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
#define ENA 3
#define IN1 A1
#define IN2 A2
#define ENB 11
#define IN3 A3
#define IN4 A4
#define SENSOR_LEFT 2
#define SENSOR_MID 12
#define SENSOR_RIGHT 13
#define ENC_LEFT A0
#define ENC_RIGHT A5
#define PPR 20
#define WHEEL_DIA 50.0
#define MM_PER_PULSE (PI * WHEEL_DIA / PPR)
int lastEncL, lastEncR;
long pulseL = 0;
long pulseR = 0;
float distL = 0.0;
float distR = 0.0;
#define SPEED_FULL 155
#define TURN_LEFT_L -200
#define TURN_LEFT_R 200
#define TURN_RIGHT_L 200
#define TURN_RIGHT_R -200
int turnState = 0;
void setup() {
pinMode(ENA, OUTPUT);
pinMode(IN1, OUTPUT);
pinMode(IN2, OUTPUT);
pinMode(ENB, OUTPUT);
pinMode(IN3, OUTPUT);
pinMode(IN4, OUTPUT);
pinMode(SENSOR_LEFT, INPUT);
pinMode(SENSOR_MID, INPUT);
pinMode(SENSOR_RIGHT, INPUT);
pinMode(ENC_LEFT, INPUT_PULLUP);
pinMode(ENC_RIGHT, INPUT_PULLUP);
lastEncL = digitalRead(ENC_LEFT);
lastEncR = digitalRead(ENC_RIGHT);
lcd.begin(16, 2);
lcd.print("Line Follower");
delay(1000);
lcd.clear();
}
void setMotor(int leftSpeed, int rightSpeed) {
if (leftSpeed > 0) {
digitalWrite(IN1, HIGH);
digitalWrite(IN2, LOW);
analogWrite(ENA, leftSpeed);
} else if (leftSpeed < 0) {
digitalWrite(IN1, LOW);
digitalWrite(IN2, HIGH);
analogWrite(ENA, -leftSpeed);
} else {
analogWrite(ENA, 0);
}
if (rightSpeed > 0) {
digitalWrite(IN3, HIGH);
digitalWrite(IN4, LOW);
analogWrite(ENB, rightSpeed);
} else if (rightSpeed < 0) {
digitalWrite(IN3, LOW);
digitalWrite(IN4, HIGH);
analogWrite(ENB, -rightSpeed);
} else {
analogWrite(ENB, 0);
}
}
void readEncoder()
{
int nowL = digitalRead(ENC_LEFT);
int nowR = digitalRead(ENC_RIGHT);
if (nowL == HIGH && lastEncL == LOW)
{
pulseL++;
distL += MM_PER_PULSE;
}
if (nowR == HIGH && lastEncR == LOW)
{
pulseR++;
distR += MM_PER_PULSE;
}
lastEncL = nowL;
lastEncR = nowR;
}
void loop() {
int leftBlack = digitalRead(SENSOR_LEFT);
int midBlack = !digitalRead(SENSOR_MID);
int rightBlack = digitalRead(SENSOR_RIGHT);
readEncoder();
if (turnState == 0) {
if (leftBlack == 1 && rightBlack == 1) {
setMotor(SPEED_FULL, SPEED_FULL);
lcd.setCursor(0, 0);
lcd.print("Status: End Point ");
}
else if (leftBlack == 1) {
turnState = 1;
}
else if (rightBlack == 1) {
turnState = 2;
}
else {
setMotor(SPEED_FULL, SPEED_FULL);
lcd.setCursor(0, 0);
lcd.print("Status: Full Speed");
}
}
else if (turnState == 1) {
setMotor(TURN_LEFT_L, TURN_LEFT_R);
lcd.setCursor(0, 0);
lcd.print("Status: Turn Left ");
if (midBlack == 1) {
turnState = 0;
}
}
else if (turnState == 2) {
setMotor(TURN_RIGHT_L, TURN_RIGHT_R);
lcd.setCursor(0, 0);
lcd.print("Status: Turn Right");
if (midBlack == 1) {
turnState = 0;
}
}
lcd.setCursor(0, 1);
lcd.print("L:"); lcd.print(leftBlack);
lcd.print(" M:"); lcd.print(midBlack);
lcd.print(" R:"); lcd.print(rightBlack);
}