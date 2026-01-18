#include <Servo.h>

// ——— Pin definitions ———
// Servos
Servo servoLeft, servoRight;
const int LEFT_SERVO_PIN  = 13;
const int RIGHT_SERVO_PIN = 12;

// QTI (“line”) sensors
const int Left_QTI_PIN   = 6;  // 1 = black, 0 = white
const int Right_QTI_PIN  = 5;

// Ultrasonic (“bot detect”) sensor
const int TRIGGER_PIN    = 8;
const int ECHO_PIN       = 7;
const float US_THRESHOLD = 60.0;   // cm

// IR (“fine aim”) sensors
const int Left_IR_LED_PIN  = 9;
const int Left_IR_REC_PIN  = 10;   // 0 = object, 1 = no object
const int Right_IR_LED_PIN = 2;
const int Right_IR_REC_PIN = 3;

// ——— timing & speed constants ———
const int BACK_TIME_MS     = 2000;
const int BASE_FORWARD_L   = 4500;
const int BASE_FORWARD_R   = -1500;
const int BASE_BACK_L      = -1500;
const int BASE_BACK_R      = 4500;
const int STOP_SIG         = 1500;

float distance, duration;

void setup() {
  Serial.begin(9600);

  // attach servos
  servoLeft.attach(LEFT_SERVO_PIN);
  servoRight.attach(RIGHT_SERVO_PIN);

  // QTI pins
  pinMode(Left_QTI_PIN,  INPUT);
  pinMode(Right_QTI_PIN, INPUT);

  // ultrasonic pins
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN,    INPUT);

  // IR pins
  pinMode(Left_IR_LED_PIN,  OUTPUT);
  pinMode(Right_IR_LED_PIN, OUTPUT);
  pinMode(Left_IR_REC_PIN,  INPUT);
  pinMode(Right_IR_REC_PIN, INPUT);

 while (digitalRead(Left_QTI_PIN) && digitalRead(Right_QTI_PIN)){
  Serial.print(digitalRead(Left_QTI_PIN));
Serial.println(digitalRead(Right_QTI_PIN));
    servoLeft.writeMicroseconds(BASE_FORWARD_L);
    servoRight.writeMicroseconds(BASE_FORWARD_R);
  }
  servoLeft.writeMicroseconds(BASE_BACK_L);
  servoRight.writeMicroseconds(BASE_BACK_R);
  delay(1000);
  stopMotors();
}

void loop() {
  bool leftLine  = digitalRead(Left_QTI_PIN);
  bool rightLine = digitalRead(Right_QTI_PIN);
  readDistance();

  // hit a white line, back up & re-acquire bot 
  if (!leftLine || !rightLine) {
    backUp();
    spinUntilBot();
    return;
  }

  // detected a bot, approach with IR steering 
  if (distance < US_THRESHOLD) {
    approachBotWithIR();
    return;
  }

  // otherwise, spin in place until spot a bot (or hit white)
  spinUntilBot();
}


void readDistance() {
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2.0;
  Serial.print("US dist: ");
  Serial.println(distance);
}

void backUp() {
  servoLeft.writeMicroseconds(BASE_BACK_L);
  servoRight.writeMicroseconds(BASE_BACK_R);
  delay(BACK_TIME_MS);
  stopMotors();
}

void spinUntilBot() {
  // spin until distance<threshold (bot seen) OR QTI hits white
  bool leftLine, rightLine;
  do {
    // spin in place: left forward, right backward
    servoLeft.writeMicroseconds(BASE_FORWARD_L);
    servoRight.writeMicroseconds(BASE_BACK_R);

    leftLine  = digitalRead(Left_QTI_PIN);
    rightLine = digitalRead(Right_QTI_PIN);
    readDistance();
    delay(20);
  } while (leftLine && rightLine && distance >= US_THRESHOLD);

  stopMotors();
}

void approachBotWithIR() {
  // drive toward bot; use IR to steer
  int leftIR, rightIR;
  bool leftLine, rightLine;
 
  do {
    // emit & read left IR
    tone(Left_IR_LED_PIN, 38000, 8);
    delay(1);
    leftIR = digitalRead(Left_IR_REC_PIN);
    delay(1);

    // emit & read right IR
    tone(Right_IR_LED_PIN, 38000, 8);
    delay(1);
    rightIR = digitalRead(Right_IR_REC_PIN);
    delay(1);

    leftLine  = digitalRead(Left_QTI_PIN);
    rightLine = digitalRead(Right_QTI_PIN);
    Serial.print(leftIR);
    Serial.println(rightIR);
    // steer based on IR:
    if (leftIR == 0) {
      Serial.println("turning left");
      // target is on left → turn left while moving
      servoLeft.writeMicroseconds(1550);
      servoRight.writeMicroseconds(BASE_FORWARD_R);
    }
    else if (rightIR == 0) {
            Serial.println("turning right");

      // target on right → turn right
      servoLeft.writeMicroseconds(BASE_FORWARD_L);
      servoRight.writeMicroseconds(1550);
    }
    else {
      // go straight
      servoLeft.writeMicroseconds(BASE_FORWARD_L);
      servoRight.writeMicroseconds(BASE_FORWARD_R);
    }

    readDistance();
    delay(20);
  } 
  // keep going while bot is near and no white event
  while (distance < US_THRESHOLD && leftLine && rightLine);

  stopMotors();
}

void stopMotors() {
  servoLeft.writeMicroseconds(STOP_SIG);
  servoRight.writeMicroseconds(STOP_SIG);
}
