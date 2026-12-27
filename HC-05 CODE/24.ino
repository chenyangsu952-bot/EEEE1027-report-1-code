#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
#define BT Serial
int FULL_SPEED = 255;
const int ENA = 3;
const int IN1 = A1;
const int IN2 = A2;
const int ENB = 11;
const int IN3 = A3;
const int IN4 = A4;
char hist[13];
int histLen = 0;
unsigned long rxCount = 0;
char curCmd = 'S';
char lcdBuf[17];
unsigned long ledOff = 0;
void fill16(char *s) {
int n = strlen(s);
if (n > 16) { n = 16;s[16] = '\0'; }
while (n < 16) { s[n] = ' '; n++; }
s[16] = '\0';
}
void setMotor(int leftSpeed, int rightSpeed) {
if (leftSpeed >= 0) {
digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
analogWrite(ENA, leftSpeed);
} else {
digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
analogWrite(ENA, -leftSpeed);
}
if (rightSpeed >= 0) {
digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
analogWrite(ENB, rightSpeed);
} else {
digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
analogWrite(ENB, -rightSpeed);
}
}
void applyCmd(char c) {
if (c >= 'a'&& c <= 'z') c = c - 32;
if (c == 'F') {
curCmd = 'F';
setMotor(FULL_SPEED, FULL_SPEED);
} else if (c == 'B') {
curCmd = 'B';
setMotor(-FULL_SPEED, -FULL_SPEED);
} else if (c == 'R') {
curCmd = 'R';
setMotor(FULL_SPEED, -FULL_SPEED);
} else if (c == 'L') {
curCmd = 'L';
setMotor(-FULL_SPEED, FULL_SPEED);
} else if (c == 'S') {
curCmd = 'S';
setMotor(0, 0);
}
}
void pushHist(char c) {
if (c < 32 || c > 126) return;
if (histLen < 12) {
hist[histLen] = c;
histLen++;
hist[histLen] = '\0';
} else {
for (int i = 1; i < 12; i++) hist[i - 1] = hist[i];
hist[11] = c;
}
}
void drawLcd() {
snprintf(lcdBuf, sizeof(lcdBuf), "RX:%s", hist);
fill16(lcdBuf);
lcd.setCursor(0, 0);
lcd.print(lcdBuf);
snprintf(lcdBuf, sizeof(lcdBuf), "n:%lu CMD:%c", rxCount, curCmd);
fill16(lcdBuf);
lcd.setCursor(0, 1);
lcd.print(lcdBuf);
}
void setup() {
pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
pinMode(13, OUTPUT);
digitalWrite(13, LOW);
setMotor(0, 0);
lcd.begin(16, 2);
lcd.clear();
drawLcd();
BT.begin(9600);
}
void loop() {
bool got = false;
while (BT.available() > 0) {
char c = BT.read();
rxCount++;
pushHist(c);
applyCmd(c);
got = true;
digitalWrite(13, HIGH);
ledOff = millis() + 80;
}
if (got) drawLcd();
if (ledOff != 0 && millis() > ledOff) {
digitalWrite(13, LOW);
ledOff = 0;
}
}