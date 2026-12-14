/*

  San, Aye Nyein 
  24-03303
  Final Exam: Parking Lot Car Counter
 
  What it does
  - Entrance sensor detects a car  -> count goes up by 1
  - Exit sensor detects a car      -> count goes down by 1
  - Count is limited to 0..9 (capacity = 9 cars)
  - 7-segment display shows the current count
  - Green LED = spaces available, Red LED = lot full
  - Buzzer sounds while an extra car tries to enter a full lot

  Hardware (TinkerCAD)
  - Arduino Uno
  - 2x HC-SR04 ultrasonic sensors (entrance, exit)
  - 1x 7-segment display (COMMON ANODE: COM wired to 5V)
  - 7x 220 ohm resistors on the segment lines
  - 1x green LED + 1x red LED (each with a 220 ohm resistor)
  - 1x piezo buzzer

  Pin map
  - D2  = entrance TRIG      D3  = entrance ECHO
  - D4  = exit TRIG          D5  = exit ECHO
  - D6..D12 = segments a, b, c, d, e, f, g
  - A0  = green LED          A1  = red LED
  - A2  = buzzer (+ leg)
*/


// SETTINGS 
#define COMMON_ANODE true               
const int MAX_CARS = 9;                 // parking capacity
const int DETECT_CM = 20;               // a car is detected if closer than this (cm)
const unsigned long LOCKOUT = 1000;     // minimum time (ms) between counts on one sensor

// PIN DEFINITIONS
const int TRIG_IN  = 2;                 // entrance sensor trigger
const int ECHO_IN  = 3;                 // entrance sensor echo
const int TRIG_OUT = 4;                 // exit sensor trigger
const int ECHO_OUT = 5;                 // exit sensor echo

const int SEG[7] = {6, 7, 8, 9, 10, 11, 12};  // segments a, b, c, d, e, f, g

const int GREEN_LED = A0;               // lights when spaces are available
const int RED_LED   = A1;               // lights when the lot is full
const int BUZZER    = A2;               // full-lot alert

// DIGIT PATTERNS
// Each row is one digit (0-9). Columns are segments a b c d e f g.
// 1 = segment ON, 0 = segment OFF
const byte DIGITS[10][7] = {
  {1, 1, 1, 1, 1, 1, 0},   // 0
  {0, 1, 1, 0, 0, 0, 0},   // 1
  {1, 1, 0, 1, 1, 0, 1},   // 2
  {1, 1, 1, 1, 0, 0, 1},   // 3
  {0, 1, 1, 0, 0, 1, 1},   // 4
  {1, 0, 1, 1, 0, 1, 1},   // 5
  {1, 0, 1, 1, 1, 1, 1},   // 6
  {1, 1, 1, 0, 0, 0, 0},   // 7
  {1, 1, 1, 1, 1, 1, 1},   // 8
  {1, 1, 1, 1, 0, 1, 1}    // 9
};


// STATE VARIABLES
int carCount = 0;                       // cars currently in the lot

bool entranceBlocked = false;           // true while a car stays in front of the entrance sensor
bool exitBlocked = false;               // true while a car stays in front of the exit sensor
bool rejecting = false;                 // true while a car is turned away (lot full)

unsigned long lastEntranceTime = 0;     // time of the last entrance count
unsigned long lastExitTime = 0;         // time of the last exit count



// FUNCTION: readDistanceCm
// Sends an ultrasonic pulse and returns the distance in cm.
// Returns 999 when no echo is received (nothing in range).
long readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);           
  digitalWrite(trigPin, HIGH);          // 10 microsecond trigger pulse
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  
  long duration = pulseIn(echoPin, HIGH, 30000);   // 30 ms timeout avoids freezing
  if (duration == 0) {
    return 999;                         // no echo received
  }
  return duration * 0.034 / 2;          // sound speed: 0.034 cm per microsecond, round trip
}

// ==========================================================
// FUNCTION: showDigit
// Shows a number (0-9) on the 7-segment display.
// ==========================================================
void showDigit(int number) {
  for (int i = 0; i < 7; i++) {
    bool segmentOn = DIGITS[number][i];
    if (COMMON_ANODE) {
      segmentOn = !segmentOn;           // common anode: LOW turns a segment ON
    }
    digitalWrite(SEG[i], segmentOn);
  }
}


// FUNCTION: updateIndicators
// Refreshes the display and the green/red LEDs from carCount.
void updateIndicators() {
  showDigit(carCount);

  bool lotFull = (carCount >= MAX_CARS);
  digitalWrite(RED_LED, lotFull);       // red ON when full
  digitalWrite(GREEN_LED, !lotFull);    // green ON when spaces are available
}



// SETUP: runs once at start
void setup() {
  // Sensor pins
  pinMode(TRIG_IN, OUTPUT);
  pinMode(ECHO_IN, INPUT);
  pinMode(TRIG_OUT, OUTPUT);
  pinMode(ECHO_OUT, INPUT);

  // Display segment pins
  for (int i = 0; i < 7; i++) {
    pinMode(SEG[i], OUTPUT);
  }

  // LEDs and buzzer
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  updateIndicators();                   // start by showing 0 with the green LED on
}


// LOOP: runs continuously
// Both sensors are checked every cycle, so simultaneous
// entry and exit events are both handled.
void loop() {
  unsigned long now = millis();

  // ENTRANCE
  bool entranceDetected = readDistanceCm(TRIG_IN, ECHO_IN) < DETECT_CM;

  // Count only when a NEW car arrives 
  if (entranceDetected && !entranceBlocked && (now - lastEntranceTime > LOCKOUT)) {
    if (carCount < MAX_CARS) {
      carCount++;                       // space available: accept the car
      updateIndicators();
    } else {
      rejecting = true;                 // lot full: reject the car and start the alarm
    }
    lastEntranceTime = now;
  }

  if (!entranceDetected) {
    rejecting = false;                  // the extra car left, so stop the alarm
  }

  if (rejecting) {
    tone(BUZZER, 1000);                 // sound the buzzer while the extra car waits
  } else {
    noTone(BUZZER);                     // buzzer off
  }

  entranceBlocked = entranceDetected;   // remember the state for the next cycle

  //  EXIT 
  bool exitDetected = readDistanceCm(TRIG_OUT, ECHO_OUT) < DETECT_CM;

  if (exitDetected && !exitBlocked && (now - lastExitTime > LOCKOUT)) {
    if (carCount > 0) {
      carCount--;                       // a car left (never goes below 0)
      updateIndicators();
    }
    lastExitTime = now;
  }

  exitBlocked = exitDetected;           // remember the state for the next cycle

  delay(50);                            // short pause between readings
}
