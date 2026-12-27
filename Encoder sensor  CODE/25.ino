#include <LiquidCrystal.h>
#include <string.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
const int ENA = 3;
const int IN1 = A1;
const int IN2 = A2;

const int ENB = 11;
const int IN3 = A3;
const int IN4 = A4;

const int SENSOR_LEFT = 2;
const int SENSOR_MID = 12;
const int SENSOR_RIGHT = 13;

const int ENCODER_PIN = 1; // D1
const float ENCODER_PPR = 20.0;

const float WHEEL_DIAMETER = 5.0;

const float WHEEL_CIRCUMFERENCE =
3.1415926 * WHEEL_DIAMETER;

const float TARGET_DISTANCE = 420.0;

unsigned long encoderPulses = 0;

int lastEncoderState = HIGH;

unsigned long lastTimeLcd = 0;
unsigned long lastDistLcd = 0;
unsigned long bootTime = 0;
unsigned long freezeMillis = 0;
float freezeDistance = 0.0;
bool displayFrozen = false;
char lcdBuf[17];

int RUN_SPEED = 150;
int TURN_SPEED = 140;
int SLOW_SPEED = -150;

const unsigned long EXIT_TURN_DELAY = 150;
// ==================================================
// 7. GROUP SETTINGS
// ==================================================

// Group 42 = EVEN
const unsigned long STOP_DURATION = 3000;
// ==================================================
// 8. DISTANCE STOP SYSTEM
// ==================================================
bool distancePauseActive = false;
bool distancePauseCompleted = false;
unsigned long distancePauseStart = 0;
// ==================================================
// 9. LINE FOLLOWING STATE
// ==================================================
int actionState = 0;
unsigned long exitTurnEndTime = 0;
// ==================================================
// 10. FINISH LINE DETECTION
// ==================================================
bool isStopped = false;
unsigned long finishWindowStart = 0;
bool hitLeft = false;
bool hitMid = false;
bool hitRight = false;
const unsigned long FINISH_WINDOW = 200;

const unsigned long TERMINAL_IMMUNITY_TIME = 20000;
// ==================================================
// 11. DISTANCE CALCULATION
// ==================================================
float getDistance() {
return (encoderPulses / ENCODER_PPR) * WHEEL_CIRCUMFERENCE;
}
// ==================================================
// 12. LCD STRING FUNCTION
// ==================================================
void fill16(char *s) {
int n = strlen(s);
if (n > 16) {
n = 16;
s[16] = '\0';
}
while (n < 16) {
s[n] = ' ';
n++;
}
s[16] = '\0';
}

// ==================================================
// 13. ENCODER READING
// ==================================================
void readEncoder() {
int currentState = digitalRead(ENCODER_PIN);
// Count one falling edge per slot
if (lastEncoderState == HIGH &&
currentState == LOW) {
encoderPulses++;
}
lastEncoderState = currentState;
}
// ==================================================
// 14. MOTOR CONTROL
// ==================================================
void setMotor(int leftSpeed, int rightSpeed) {
leftSpeed = constrain(leftSpeed, -255, 255);
rightSpeed = constrain(rightSpeed, -255, 255);
if (leftSpeed >= 0) {
digitalWrite(IN1, HIGH);
digitalWrite(IN2, LOW);
analogWrite(ENA, leftSpeed);


} else {
digitalWrite(IN1, LOW);
digitalWrite(IN2, HIGH);
analogWrite(ENA, -leftSpeed);
}
if (rightSpeed >= 0) {
digitalWrite(IN3, HIGH);
digitalWrite(IN4, LOW);
analogWrite(ENB, rightSpeed);
} else {
digitalWrite(IN3, LOW);
digitalWrite(IN4, HIGH);
analogWrite(ENB, -rightSpeed);
}
}
// ==================================================
// 15. LCD DISPLAY
// ==================================================
void updateLCD() {
unsigned long now = millis();

// Freeze display at final stop
if (isStopped && !displayFrozen) {
freezeMillis = now;
freezeDistance = getDistance();
displayFrozen = true;
}
// TIME DISPLAY - every 200ms
if (now - lastTimeLcd >= 200) {
unsigned long shownMillis =
displayFrozen ? freezeMillis : now;
char num[12];
dtostrf(
(shownMillis - bootTime) / 1000.0, 0, 1, num
);
snprintf(lcdBuf, sizeof(lcdBuf), "Time:%ss", num);
fill16(lcdBuf);
lcd.setCursor(0, 0);

lcd.print(lcdBuf);
lastTimeLcd = now;
}
// DISTANCE DISPLAY - every 200ms
if (now - lastDistLcd >= 200) {
float distance =
displayFrozen ? freezeDistance : getDistance();
char num[12];
dtostrf(distance, 0, 1, num);
snprintf(lcdBuf, sizeof(lcdBuf), "Dist:%s cm", num);
fill16(lcdBuf);
lcd.setCursor(0, 1);
lcd.print(lcdBuf);
lastDistLcd = now;
}
}
// ==================================================
// 16. SETUP
// ==================================================
void setup() {

bootTime = millis();
pinMode(ENA, OUTPUT);
pinMode(IN1, OUTPUT);
pinMode(IN2, OUTPUT);
pinMode(ENB, OUTPUT);
pinMode(IN3, OUTPUT);
pinMode(IN4, OUTPUT);
pinMode(SENSOR_LEFT, INPUT);
pinMode(SENSOR_MID, INPUT);
pinMode(SENSOR_RIGHT, INPUT);
// D1 Encoder input
pinMode(ENCODER_PIN, INPUT_PULLUP);
lastEncoderState = digitalRead(ENCODER_PIN);
lcd.begin(16, 2);
lcd.clear();
lcd.setCursor(0, 0);
lcd.print("Time:0.0s");
lcd.setCursor(0, 1);
lcd.print("Dist:0.0 cm");
setMotor(0, 0);
}

// ==================================================
// 17. MAIN LOOP
// ==================================================
void loop() {
unsigned long currentMillis = millis();
// Read encoder continuously
readEncoder();
// Update LCD
updateLCD();
float currentDistance = getDistance();
// ------------------------------------------------
// FINAL STOP
// ------------------------------------------------
if (isStopped) {
setMotor(0, 0);
return;
}
// ------------------------------------------------
// DISTANCE REACHED: STOP FOR 3 SECONDS
// ------------------------------------------------
if (!distancePauseCompleted &&
!distancePauseActive &&

currentDistance >= TARGET_DISTANCE) {
distancePauseActive = true;
distancePauseStart = currentMillis;
setMotor(0, 0);
}
// During the 3-second stop
if (distancePauseActive) {
setMotor(0, 0);
if (currentMillis - distancePauseStart
>= STOP_DURATION) {
distancePauseActive = false;
distancePauseCompleted = true;
} else {
return;
}
}
// ------------------------------------------------
// READ LINE SENSORS
// ------------------------------------------------
int leftVal = digitalRead(SENSOR_LEFT);

int midVal = digitalRead(SENSOR_MID);
int rightVal = digitalRead(SENSOR_RIGHT);
// ------------------------------------------------
// FINISH LINE DETECTION
// ------------------------------------------------
if (finishWindowStart == 0) {
if (leftVal == LOW ||
midVal == HIGH ||
rightVal == LOW) {
finishWindowStart = currentMillis;
hitLeft = false;
hitMid = false;
hitRight = false;
}
}
if (finishWindowStart != 0) {
if (leftVal == LOW) {
hitLeft = true;
}
if (midVal == HIGH) {
hitMid = true;
}
if (rightVal == LOW) {

hitRight = true;
}
// All three sensors detected
if (hitLeft && hitMid && hitRight) {
if (currentMillis - bootTime >= TERMINAL_IMMUNITY_TIME) {
isStopped = true;
setMotor(0, 0);
return;
}
}
// Reset detection window
if (currentMillis - finishWindowStart >
FINISH_WINDOW) {
finishWindowStart = 0;
}
}
// ------------------------------------------------
// NORMAL LINE FOLLOWING
// ------------------------------------------------
if (leftVal == LOW && midVal == LOW) {

actionState = 1;
exitTurnEndTime = 0;
}
else if (rightVal == LOW && midVal == LOW) {
actionState = 2;
exitTurnEndTime = 0;
}
// Turning exit control
if (actionState == 1 || actionState == 2) {
if (midVal == HIGH) {
if (exitTurnEndTime == 0) {
exitTurnEndTime =
currentMillis + EXIT_TURN_DELAY;
}
}
if (exitTurnEndTime != 0 &&
currentMillis >= exitTurnEndTime) {
actionState = 0;
exitTurnEndTime = 0;
}

} else {
if (midVal == HIGH) {
actionState = 0;
}
}
// ------------------------------------------------
// EXECUTE MOTOR ACTIONS
// ------------------------------------------------
if (actionState == 1) {
setMotor(SLOW_SPEED, TURN_SPEED);
}
else if (actionState == 2) {
setMotor(TURN_SPEED, SLOW_SPEED);
}
else {
setMotor(RUN_SPEED, RUN_SPEED);
}
}