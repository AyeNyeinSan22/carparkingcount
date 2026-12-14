
/*
  San, Aye Nyein
  24-03303
  Final Exam: Parking Lot Car Counter

  Features:
  - Entrance increments count
  - Exit decrements count
  - Capacity limited to 0..9
  - Common-anode 7-segment display
  - Green LED = spaces available
  - Red LED = lot full
  - Buzzer = rejected entry at full capacity
  - Simultaneous entry and exit handled together
*/

// SETTINGS
#define COMMON_ANODE true

const int MAX_CARS = 9;
const int DETECT_CM = 20;
const unsigned long LOCKOUT = 1000;

// PIN DEFINITIONS
const int TRIG_IN  = 2;
const int ECHO_IN  = 3;
const int TRIG_OUT = 4;
const int ECHO_OUT = 5;

const int SEG[7] = {6, 7, 8, 9, 10, 11, 12};

const int GREEN_LED = A0;
const int RED_LED   = A1;
const int BUZZER    = A2;

// DIGIT PATTERNS: a,b,c,d,e,f,g
const byte DIGITS[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

// STATE VARIABLES
int carCount = 0;

bool entranceBlocked = false;
bool exitBlocked = false;
bool rejecting = false;

unsigned long lastEntranceTime = 0;
unsigned long lastExitTime = 0;

// READ ULTRASONIC DISTANCE
long readDistanceCm(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return 999;
  }

  return duration * 0.034 / 2;
}

// DISPLAY DIGIT
void showDigit(int number) {

  number = constrain(number, 0, 9);

  for (int i = 0; i < 7; i++) {

    bool segmentOn = DIGITS[number][i];

    if (COMMON_ANODE) {
      segmentOn = !segmentOn;
    }

    digitalWrite(SEG[i], segmentOn);
  }
}

// UPDATE DISPLAY AND INDICATORS
void updateIndicators() {

  showDigit(carCount);

  bool lotFull = (carCount >= MAX_CARS);

  digitalWrite(RED_LED, lotFull);
  digitalWrite(GREEN_LED, !lotFull);
}

// SETUP
void setup() {

  pinMode(TRIG_IN, OUTPUT);
  pinMode(ECHO_IN, INPUT);

  pinMode(TRIG_OUT, OUTPUT);
  pinMode(ECHO_OUT, INPUT);

  digitalWrite(TRIG_IN, LOW);
  digitalWrite(TRIG_OUT, LOW);

  for (int i = 0; i < 7; i++) {
    pinMode(SEG[i], OUTPUT);
  }

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // Allow the first event immediately after startup
  lastEntranceTime = millis() - LOCKOUT;
  lastExitTime = millis() - LOCKOUT;

  updateIndicators();
}

// MAIN LOOP
void loop() {

  unsigned long now = millis();

  // READ BOTH SENSORS
  bool entranceDetected =
      readDistanceCm(TRIG_IN, ECHO_IN) < DETECT_CM;

  bool exitDetected =
      readDistanceCm(TRIG_OUT, ECHO_OUT) < DETECT_CM;

  // DETECT NEW EVENTS
  bool entryEvent =
      entranceDetected &&
      !entranceBlocked &&
      (now - lastEntranceTime >= LOCKOUT);

  bool exitEvent =
      exitDetected &&
      !exitBlocked &&
      (now - lastExitTime >= LOCKOUT);

  // PROCESS EXIT FIRST
  // This allows a simultaneous exit to free a space.
  int nextCount = carCount;

  if (exitEvent && nextCount > 0) {
    nextCount--;
  }

  // PROCESS ENTRY
  bool entryRejected = false;

  if (entryEvent) {

    if (nextCount < MAX_CARS) {
      nextCount++;
    } else {
      entryRejected = true;
    }
  }

  // UPDATE COUNT
  if (nextCount != carCount) {
    carCount = nextCount;
    updateIndicators();
  }

  // UPDATE EVENT TIMERS
  if (entryEvent) {
    lastEntranceTime = now;
  }

  if (exitEvent) {
    lastExitTime = now;
  }

  // FULL LOT ALARM
  if (entryRejected) {
    rejecting = true;
  }

  // Stop alarm when car leaves or space becomes available
  if (!entranceDetected || carCount < MAX_CARS) {
    rejecting = false;
  }

  if (rejecting) {
    tone(BUZZER, 1000);
  } else {
    noTone(BUZZER);
  }

  // REMEMBER SENSOR STATES
  entranceBlocked = entranceDetected;
  exitBlocked = exitDetected;

  delay(50);
}
