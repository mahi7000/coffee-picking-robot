#include <Servo.h>
#include <Wire.h>
#include <VL53L0X.h>

// =================== PINS ===================
// Servos
Servo baseServo, shoulderServo, elbowServo, wristServo, gripperServo;
const int BASE_SERVO_PIN = 5;
const int SHOULDER_SERVO_PIN = 6;
const int ELBOW_SERVO_PIN = 9;
const int WRIST_SERVO_PIN = 10;
const int GRIPPER_SERVO_PIN = 11;

// Emergency + Mode
const int emergencyStopPin = 3;
const int modeSwitchPin = A5;

// Color Sensor (TCS3200)
const int S0_PIN = A0;
const int S1_PIN = A1;
const int S2_PIN = A2;
const int S3_PIN = A3;
const int OUT_PIN = A4;

// Distance Sensor
VL53L0X distanceSensor;

// =================== VARIABLES ===================
// Servo angles
int baseAngle = 90, shoulderAngle = 90, elbowAngle = 90, wristAngle = 90, gripperAngle = 90;
const int moveStep = 1;

// Color Sensor Calibration
int redMin=0, redMax=1023;
int greenMin=0, greenMax=1023;
int blueMin=0, blueMax=1023;
bool calibrated = false;

// Scan / Auto
const float RIPE_RED_RATIO = 0.45;
const float MIN_DISTANCE = 5.0;
const float MAX_DISTANCE = 30.0;
int scanPosition = 0;
unsigned long lastScanTime = 0;
const unsigned long SCAN_INTERVAL = 1000;

// Modes
enum SystemMode { MODE_AUTO_SCAN, MODE_CALIBRATE, MODE_ERROR };
SystemMode currentMode = MODE_AUTO_SCAN;

// =================== SETUP ===================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Coffee Picking Robot Starting...");

  // Attach servos
  baseServo.attach(BASE_SERVO_PIN);
  shoulderServo.attach(SHOULDER_SERVO_PIN);
  elbowServo.attach(ELBOW_SERVO_PIN);
  wristServo.attach(WRIST_SERVO_PIN);
  gripperServo.attach(GRIPPER_SERVO_PIN);

  pinMode(emergencyStopPin, INPUT_PULLUP);
  pinMode(modeSwitchPin, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);

  // Initialize servos to default angles
  baseServo.write(baseAngle);
  shoulderServo.write(shoulderAngle);
  elbowServo.write(elbowAngle);
  wristServo.write(wristAngle);
  gripperServo.write(gripperAngle);

  // Color sensor setup
  pinMode(S0_PIN, OUTPUT); pinMode(S1_PIN, OUTPUT);
  pinMode(S2_PIN, OUTPUT); pinMode(S3_PIN, OUTPUT);
  pinMode(OUT_PIN, INPUT);
  digitalWrite(S0_PIN, HIGH); digitalWrite(S1_PIN, LOW);

  // Distance sensor setup
  Wire.begin();
  if (!distanceSensor.init()) {
    Serial.println("VL53L0X failed!");
    currentMode = MODE_ERROR;
  } else {
    distanceSensor.setTimeout(500);
    distanceSensor.startContinuous();
    Serial.println("VL53L0X initialized.");
  }
}

// =================== LOOP ===================
void loop() {
  // Emergency stop
  if (digitalRead(emergencyStopPin) == LOW) { emergencyStop(); return; }

  // Mode switch
  if (digitalRead(modeSwitchPin) == LOW) {
    delay(50);
    if (digitalRead(modeSwitchPin) == LOW) toggleMode();
    delay(500);
  }

  // Autonomous modes
  switch(currentMode) {
    case MODE_AUTO_SCAN: autoScanControl(); break;
    case MODE_CALIBRATE: calibrationControl(); break;
    case MODE_ERROR: errorControl(); break;
  }

  delay(10);
}

// =================== AUTONOMOUS CONTROL ===================
void autoScanControl() {
  if (millis() - lastScanTime < SCAN_INTERVAL) return;

  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("=== Auto Scan ===");
  moveToScanPosition(scanPosition);

  float redRatio = readRedRatio();
  float distance = readDistanceCM();

  // Ignore invalid distance readings
  if (distance < 0) {
    Serial.println("Distance sensor timeout!");
    lastScanTime = millis();
    digitalWrite(LED_BUILTIN, LOW);
    return;
  }

  Serial.print("Scan Pos: "); Serial.print(scanPosition);
  Serial.print(" | Red Ratio: "); Serial.print(redRatio);
  Serial.print(" | Distance: "); Serial.println(distance);

  if (redRatio > RIPE_RED_RATIO && distance > MIN_DISTANCE && distance < MAX_DISTANCE) {
    Serial.println(">>> Ripe cherry detected! Picking...");
    pickCherrySequence();
  }

  scanPosition = (scanPosition + 1) % 5;
  lastScanTime = millis();
  digitalWrite(LED_BUILTIN, LOW);
}

void moveToScanPosition(int pos) {
  int baseAngles[] = {60,75,90,105,120};
  int shoulderAngles[] = {70,80,85,80,70};
  int elbowAngles[] = {100,105,110,105,100};
  int wristAngles[] = {90,90,90,90,90}; // keep wrist neutral

  smoothMove(baseAngle, baseAngles[pos], &baseServo);
  smoothMove(shoulderAngle, shoulderAngles[pos], &shoulderServo);
  smoothMove(elbowAngle, elbowAngles[pos], &elbowServo);
  smoothMove(wristAngle, wristAngles[pos], &wristServo);
}

void pickCherrySequence() {
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("Starting pick sequence...");

  // 1. Orient wrist
  smoothMove(wristAngle, constrain(100,0,180), &wristServo);
  delay(300);

  // 2. Open gripper
  smoothMove(gripperAngle, constrain(45,0,180), &gripperServo);
  delay(300);

  // 3. Approach cherry
  int targetElbow = constrain(elbowAngle - 10, 0, 180);
  smoothMove(elbowAngle, targetElbow, &elbowServo);
  smoothMove(wristAngle, constrain(80,0,180), &wristServo);
  delay(300);

  // 4. Close gripper
  smoothMove(gripperAngle, constrain(135,0,180), &gripperServo);
  delay(500);

  // 5. Detach (lift and twist)
  smoothMove(shoulderAngle, constrain(shoulderAngle - 8,0,180), &shoulderServo);
  smoothMove(wristAngle, constrain(90,0,180), &wristServo); // Neutral
  delay(300);

  // 6. Return to scanning position
  smoothMove(elbowAngle, constrain(100,0,180), &elbowServo);
  smoothMove(shoulderAngle, constrain(80,0,180), &shoulderServo);

  // 7. Release cherry
  smoothMove(gripperAngle, constrain(45,0,180), &gripperServo);
  delay(300);

  Serial.println("Pick sequence complete!");
  digitalWrite(LED_BUILTIN, LOW);
}

// =================== UTILITY FUNCTIONS ===================
void smoothMove(int &currentAngle, int targetAngle, Servo* servo){
  targetAngle = constrain(targetAngle, 0, 180);
  if(currentAngle==targetAngle) return;
  int step = (targetAngle>currentAngle)?1:-1;
  for(int i=currentAngle; step>0 ? i<=targetAngle : i>=targetAngle; i+=step){
    servo->write(i);
    currentAngle = i;
    delay(20);
  }
  servo->write(targetAngle);
  currentAngle = targetAngle;
}

void toggleMode() {
  if(currentMode==MODE_AUTO_SCAN){ 
    currentMode=MODE_CALIBRATE; 
    Serial.println("CALIBRATION mode"); 
  }
  else if(currentMode==MODE_CALIBRATE){ 
    currentMode=MODE_AUTO_SCAN; 
    Serial.println("AUTO SCAN mode"); 
  }
}

void emergencyStop() {
  Serial.println("EMERGENCY STOP!");
  baseServo.detach(); shoulderServo.detach(); elbowServo.detach();
  wristServo.detach(); gripperServo.detach();
  while(digitalRead(emergencyStopPin)==LOW){
    digitalWrite(LED_BUILTIN,HIGH); delay(200);
    digitalWrite(LED_BUILTIN,LOW); delay(200);
  }
  baseServo.attach(BASE_SERVO_PIN); shoulderServo.attach(SHOULDER_SERVO_PIN);
  elbowServo.attach(ELBOW_SERVO_PIN); wristServo.attach(WRIST_SERVO_PIN);
  gripperServo.attach(GRIPPER_SERVO_PIN);
  baseServo.write(baseAngle); shoulderServo.write(shoulderAngle);
  elbowServo.write(elbowAngle); wristServo.write(wristAngle);
  gripperServo.write(gripperAngle);
}

// =================== COLOR & DISTANCE ===================
int readRawColor(int filter){
  switch(filter){
    case 0: digitalWrite(S2_PIN, LOW);  digitalWrite(S3_PIN, LOW); break;
    case 1: digitalWrite(S2_PIN, HIGH); digitalWrite(S3_PIN, HIGH); break;
    case 2: digitalWrite(S2_PIN, LOW);  digitalWrite(S3_PIN, HIGH); break;
  }
  delayMicroseconds(100);
  int pulse=pulseIn(OUT_PIN, LOW, 100000);
  if(pulse==0) return 0;
  return 1000000/(pulse*2);
}

float readRedRatio(){
  int r=readRawColor(0), g=readRawColor(1), b=readRawColor(2);
  if(calibrated){
    r=constrain(r-redMin,0,redMax-redMin);
    g=constrain(g-greenMin,0,greenMax-greenMin);
    b=constrain(b-blueMin,0,blueMax-blueMin);
  }
  float total=r+g+b; if(total<1) return 0; return r/total;
}

float readDistanceCM(){
  uint16_t distance=distanceSensor.readRangeContinuousMillimeters();
  if(distanceSensor.timeoutOccurred()) return -1;
  return distance/10.0;
}

void calibrateWhite(){
  int rSum=0,gSum=0,bSum=0;
  for(int i=0;i<10;i++){
    rSum+=readRawColor(0);
    gSum+=readRawColor(1);
    bSum+=readRawColor(2);
    delay(50);
  }
  redMax=rSum/10; greenMax=gSum/10; blueMax=bSum/10;
  calibrated=true;
}

void calibrateBlack(){
  int rSum=0,gSum=0,bSum=0;
  for(int i=0;i<10;i++){
    rSum+=readRawColor(0);
    gSum+=readRawColor(1);
    bSum+=readRawColor(2);
    delay(50);
  }
  redMin=rSum/10; greenMin=gSum/10; blueMin=bSum/10;
}

void calibrationControl() {
  Serial.println("=== CALIBRATION MODE ===");
  Serial.println("1. Place WHITE surface under sensor");
  Serial.println("2. Waiting 5 seconds...");
  delay(5000);
  calibrateWhite();
  
  Serial.println("3. Cover sensor completely (BLACK)");
  Serial.println("4. Waiting 5 seconds...");
  delay(5000);
  calibrateBlack();
  
  Serial.println("Calibration complete!");
  Serial.println("Returning to auto mode...");
  delay(2000);
  currentMode = MODE_AUTO_SCAN;
}

void errorControl(){
  Serial.println("ERROR MODE! Check sensors.");
  delay(1000);
}