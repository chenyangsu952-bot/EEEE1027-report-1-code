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
#define TRIG_PIN 0
#define ECHO_PIN 1
#define SPEED_FULL 255
#define TURN_LEFT_L -50
#define TURN_LEFT_R 100
#define TURN_RIGHT_L 100
#define TURN_RIGHT_R -50
#define OBSTACLE_CM 10
#define END_WINDOW_MS 200
#define IMMUNE_TIME_MS 22000
int turnState = 0;
bool isEnd = false;
unsigned long startTime;
unsigned long lastLeftBlackTime;
unsigned long lastMidBlackTime;
unsigned long lastRightBlackTime;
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
pinMode(TRIG_PIN, OUTPUT);
pinMode(ECHO_PIN, INPUT);
lcd.begin(16, 2);
lcd.print("Line Follower");
delay(1000);
lcd.clear();
startTime = millis();
lastLeftBlackTime = 0;
lastMidBlackTime = 0;
lastRightBlackTime = 0;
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
float getDistance() {
digitalWrite(TRIG_PIN, LOW);
delayMicroseconds(2);
digitalWrite(TRIG_PIN, HIGH);
delayMicroseconds(10);
digitalWrite(TRIG_PIN, LOW);
long duration = pulseIn(ECHO_PIN, HIGH, 30000);
if (duration == 0) 
{
return 999;
}
return duration * 0.034 / 2;
}
void loop() {
unsigned long now = millis();
if (isEnd) {
setMotor(0, 0);
lcd.setCursor(0, 0);
lcd.print("Status: FINISH ");
lcd.setCursor(0, 1);
lcd.print(" End Of Line ");
return;
}
float distance = getDistance();
if (distance < OBSTACLE_CM) {
setMotor(0, 0);
lcd.setCursor(0, 0);
lcd.print("Status: Stop! ");
lcd.setCursor(0, 1);
lcd.print("Dist: ");
lcd.print(distance, 1);
lcd.print("cm ");
return;
}
int leftBlack = digitalRead(SENSOR_LEFT);
int midBlack = !digitalRead(SENSOR_MID);
int rightBlack = digitalRead(SENSOR_RIGHT);
if (now - startTime > IMMUNE_TIME_MS) {
if (leftBlack == 1) {
lastLeftBlackTime = now;
}
if (midBlack == 1) {
lastMidBlackTime = now;
}
if (rightBlack == 1) {
lastRightBlackTime = now;
}
if (now - lastLeftBlackTime < END_WINDOW_MS &&
now - lastMidBlackTime < END_WINDOW_MS &&
now - lastRightBlackTime < END_WINDOW_MS) {
isEnd = true;
return;
}
}
if (turnState == 0) {
if (leftBlack == 1 && rightBlack == 1) {
setMotor(SPEED_FULL, SPEED_FULL);
lcd.setCursor(0, 0);
lcd.print("Status: Mid Point ");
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