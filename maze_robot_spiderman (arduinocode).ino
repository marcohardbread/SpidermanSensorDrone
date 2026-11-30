#include <Servo.h>

// ==================================
// SERVO COLOR WHEEL
// ==================================

Servo colorServo;

const int SERVO_PIN = 12;

const int GREEN_ANGLE  = 0;    // forward
const int BLUE_ANGLE   = 45;   // 90 degree turn RIGHT (+ step forward)
const int YELLOW_ANGLE = 100;  // 90 degree turn LEFT (+ step forward)
const int RED_ANGLE    = 145;  // stop

int currentAngle = -1;

// ==================================
// ULTRASONIC SENSORS
// ==================================

const int FRONT_TRIG = 3;
const int FRONT_ECHO = 2;

const int RIGHT_TRIG = 5;
const int RIGHT_ECHO = 4;

const int LEFT_TRIG = 7;
const int LEFT_ECHO = 6;

// ==================================
// SETTINGS (edit these)
// ==================================

// Front is "blocked" at or below this distance (cm)
const int FRONT_BLOCK_CM = 15;

// Front must read blocked this many times in a row before turning
const int BLOCK_CONFIRM_READS = 2;

// A side counts as open (turnable) if it reads above this (cm) or has no echo
const int TURN_SIDE_OPEN_CM = 20;

// Exit: front, right and left all above this (or no echo)...
const int EXIT_DISTANCE = 30;
// ...for this many readings in a row
const int EXIT_CONFIRM_READS = 3;

// The exit can't trigger until at least this many turns were made.
// Set to 0 if you want the exit to be possible from the very start.
const int MIN_TURNS_BEFORE_EXIT = 1;

// How long the Spike needs to turn 90 degrees + drive its step (ms)
const unsigned long TURN_LOCKOUT_MS = 3500;

// ==================================
// STATE
// ==================================

int turnsDone = 0;
int blockCount = 0;
int exitCount = 0;

bool turning = false;
int turnDir = 0;              // 1 = right, -1 = left
unsigned long turnStartTime = 0;

bool victoryPlayed = false;

// Closest valid reading of the three sensors (0 = no echo, ignored)
float nearestDistance(float front, float right, float left) {
  float nearest = 9999;
  if (front > 0 && front < nearest) nearest = front;
  if (right > 0 && right < nearest) nearest = right;
  if (left > 0 && left < nearest) nearest = left;
  return nearest;
}

// A reading counts as open if it's far away or there was no echo
bool isOpen(float d, float limit) {
  return (d == 0 || d > limit);
}

// No echo = lots of free space, so treat it as very far
float effectiveDistance(float d) {
  return (d == 0) ? 9999 : d;
}

// ==================================
// RGB LED - COMMON CATHODE
// ==================================

const int BLUE_LED  = 8;
const int GREEN_LED = 9;
const int RED_LED   = 10;

// ==================================
// BUZZER
// ==================================

const int BUZZER = 11;

// ==================================
// SPIDER-MAN MELODY
// ==================================

#define REST 0

#define C4  262
#define D4  294
#define E4  330
#define F4  349
#define G4  392
#define A4  440
#define B4  494

#define C5  523
#define D5  587
#define E5  659
#define F5  698
#define G5  784
#define A5  880

#define Eb4 311
#define Fs4 370
#define Ab4 415
#define Bb4 466

// >>> PASTE YOUR melody[] AND durations[] HERE <<<
// (durations are in milliseconds; both arrays must be the same length)
// Placeholder fanfare below:
int melody[] = {

  // Opening: Spider-Man, Spider-Man
  C4, Eb4, G4, Fs4, Eb4, C4,

  // Repeat opening
  C4, Eb4, G4, Fs4, Eb4, C4,

  // Middle melody
  C4, Eb4, G4, Ab4, Bb4,
  C5, Bb4, Ab4, G4,
  Eb4, F4, G4
};

// Note durations
int durations[] = {

  // Opening
  250, 250, 350, 250, 250, 450,

  // Repeat
  250, 250, 350, 250, 250, 450,

  // Middle
  250, 250, 350, 250, 250,
  450, 250, 250, 350,
  250, 250, 600
};

const int MELODY_LENGTH =
  sizeof(melody) / sizeof(melody[0]);

// ==================================
// RGB COLOR CONTROL
// ==================================

void setLED(bool red, bool green, bool blue) {

  digitalWrite(RED_LED, red ? HIGH : LOW);
  digitalWrite(GREEN_LED, green ? HIGH : LOW);
  digitalWrite(BLUE_LED, blue ? HIGH : LOW);
}

void ledOff()      { setLED(false, false, false); }
void showRed()     { setLED(true, false, false); }
void showBlue()    { setLED(false, false, true); }
void showGreen()   { setLED(false, true, false); }
void showYellow()  { setLED(true, true, false); }
void showPurple()  { setLED(true, false, true); }
void showMagenta() { setLED(true, false, true); }
void showWhite()   { setLED(true, true, true); }

// ==================================
// SPIDER-MAN VICTORY LIGHT SHOW
// ==================================

void showVictoryColor(int noteNumber) {

  switch (noteNumber % 6) {
    case 0: showRed();     break;
    case 1: showBlue();    break;
    case 2: showPurple();  break;
    case 3: showWhite();   break;
    case 4: showRed();     break;
    case 5: showMagenta(); break;
  }
}

// ==================================
// VICTORY MELODY + SYNCHRONIZED LED
// ==================================

void playVictoryMelody() {

  for (int i = 0; i < MELODY_LENGTH; i++) {

    showVictoryColor(i);

    if (melody[i] != REST) {

      int soundTime = durations[i] * 0.75;

      tone(BUZZER, melody[i]);
      delay(soundTime);

      noTone(BUZZER);
      delay(durations[i] - soundTime);
    }
    else {
      noTone(BUZZER);
      delay(durations[i]);
    }
  }

  noTone(BUZZER);

  showRed();
  delay(250);

  showBlue();
  delay(250);

  showPurple();
  delay(250);

  showWhite();
  delay(500);

  showRed();
}

// ==================================
// WARNING SOUNDS (non-blocking)
// ==================================

void updateWarnings(float front, float right, float left) {

  float nearest = nearestDistance(front, right, left);

  if (nearest <= 15) {
    showRed();
    tone(BUZZER, 659, 65);
  }
  else if (nearest <= 30) {
    showYellow();
    tone(BUZZER, 523, 45);
  }
  else {
    noTone(BUZZER);
  }
}

// ==================================
// DISTANCE READING
// ==================================

float readDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(3);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration =
    pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) {
    return 0;
  }

  return duration * 0.0343 / 2;
}

// ==================================
// SERVO POSITION
// ==================================

void selectColor(int angle) {

  if (currentAngle != angle) {

    colorServo.write(angle);
    currentAngle = angle;

    Serial.print("Servo angle: ");
    Serial.println(angle);
  }
}

// ==================================
// SIGNALS
// ==================================

void signalTurn(int dir, bool showLight) {

  if (dir == 1) {
    Serial.println("TURN RIGHT - BLUE");
    selectColor(BLUE_ANGLE);
    if (showLight) showBlue();
  }
  else {
    Serial.println("TURN LEFT - YELLOW");
    selectColor(YELLOW_ANGLE);
    if (showLight) showYellow();
  }
}

void signalForward(bool showLight) {

  Serial.println("FORWARD - GREEN");
  selectColor(GREEN_ANGLE);
  if (showLight) showGreen();
}

// ==================================
// SETUP
// ==================================

void setup() {

  // FIRST THING: move the servo to green so the wheel can be aligned
  colorServo.attach(SERVO_PIN);
  selectColor(GREEN_ANGLE);

  Serial.begin(9600);

  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);

  pinMode(RIGHT_TRIG, OUTPUT);
  pinMode(RIGHT_ECHO, INPUT);

  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);

  pinMode(BUZZER, OUTPUT);

  ledOff();
  noTone(BUZZER);

  // Wheel alignment window: servo holds GREEN, green LED on
  Serial.println("Align the wheel to GREEN now (3 s)...");
  showGreen();
  delay(3000);

  // Then switch to RED (stop) for the rest of the start delay
  selectColor(RED_ANGLE);
  showRed();

  Serial.println("Starting in 2 seconds...");
  delay(2000);

  Serial.println("SPIDER-MAN MAZE ROBOT READY");
}

// ==================================
// MAIN LOOP
// ==================================

void loop() {

  float frontDistance = readDistance(FRONT_TRIG, FRONT_ECHO);
  delay(30);

  float rightDistance = readDistance(RIGHT_TRIG, RIGHT_ECHO);
  delay(30);

  float leftDistance = readDistance(LEFT_TRIG, LEFT_ECHO);
  delay(30);

  Serial.println("----------------------");

  Serial.print("Turns done: ");
  Serial.println(turnsDone);

  Serial.print("Front: ");
  Serial.println(frontDistance);

  Serial.print("Right: ");
  Serial.println(rightDistance);

  Serial.print("Left: ");
  Serial.println(leftDistance);

  // ----------------------------------
  // Exit check: no walls anywhere
  // ----------------------------------

  bool allOpen =
    isOpen(frontDistance, EXIT_DISTANCE) &&
    isOpen(rightDistance, EXIT_DISTANCE) &&
    isOpen(leftDistance,  EXIT_DISTANCE);

  if (!turning && turnsDone >= MIN_TURNS_BEFORE_EXIT && allOpen) {
    exitCount++;
  }
  else {
    exitCount = 0;
  }

  // ==================================
  // EXIT FOUND: stop + victory
  // ==================================

  if (exitCount >= EXIT_CONFIRM_READS) {

    Serial.println("SPIDER-MAN ESCAPED THE MAZE!");

    selectColor(RED_ANGLE);
    showRed();
    noTone(BUZZER);

    if (!victoryPlayed) {

      delay(600);

      playVictoryMelody();

      victoryPlayed = true;
    }
  }

  // ==================================
  // NAVIGATION: forward, turn when the front is blocked
  // ==================================

  else {

    victoryPlayed = false;

    updateWarnings(frontDistance, rightDistance, leftDistance);

    bool showNavLight =
      nearestDistance(frontDistance, rightDistance, leftDistance) > 30;

    // End of the Spike's turn + step
    if (turning && millis() - turnStartTime > TURN_LOCKOUT_MS) {
      turning = false;
      blockCount = 0;
      exitCount = 0;
    }

    if (turning) {

      // Sensors ignored while the Spike turns; hold the turn color
      signalTurn(turnDir, showNavLight);
    }

    else {

      bool frontBlocked =
        (frontDistance > 0 && frontDistance <= FRONT_BLOCK_CM);

      if (frontBlocked) {
        blockCount++;
      }
      else {
        blockCount = 0;
      }

      if (blockCount >= BLOCK_CONFIRM_READS) {

        // Front blocked: pick the open side
        bool rightOpen = isOpen(rightDistance, TURN_SIDE_OPEN_CM);
        bool leftOpen  = isOpen(leftDistance,  TURN_SIDE_OPEN_CM);

        int chosen = 0;

        if (rightOpen && leftOpen) {
          // Both open: take the side with more room (ties go right)
          chosen = (effectiveDistance(rightDistance) >=
                    effectiveDistance(leftDistance)) ? 1 : -1;
        }
        else if (rightOpen) {
          chosen = 1;
        }
        else if (leftOpen) {
          chosen = -1;
        }

        if (chosen != 0) {

          turning = true;
          turnDir = chosen;
          turnStartTime = millis();
          turnsDone++;

          signalTurn(turnDir, showNavLight);
        }
        else {

          // Dead end: front and both sides blocked
          Serial.println("DEAD END - STOP");
          selectColor(RED_ANGLE);
          showRed();
        }
      }
      else {

        signalForward(showNavLight);
      }
    }
  }

  delay(20);
}