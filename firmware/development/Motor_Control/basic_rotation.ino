#ifdef USE_TINYUSB
#include <Adafruit_TinyUSB.h>
#endif
// TMC2209 + NEMA 17 (42BYGH40-A-24DH) basic STEP/DIR test
// Adafruit Feather, TMC2209 in standalone (STEP/DIR) mode
//
// Wiring (Feather -> TMC2209):
//   13  -> DIR
//   12  -> STEP
//   11  -> MS1
//   10  -> MS2
//    9  -> DIAG
//    8  -> INDEX
//   A5  -> PDN_UART (not used in this test)

const int PIN_DIR   = 13;
const int PIN_STEP  = 12;
const int PIN_MS1   = 11;
const int PIN_MS2   = 10;
const int PIN_DIAG  = 9;
const int PIN_INDEX = 8;
const int PIN_UART  = A5;

// TMC2209 standalone microstep table (MS2, MS1):
//   0,0 = 1/8    1,0 (MS1=1, MS2=0) = 1/32
//   0,1 (MS1=0, MS2=1) = 1/64    1,1 = 1/16
// Using MS1=HIGH, MS2=HIGH -> 1/16 microstepping
const int MICROSTEPS = 16;
const int STEPS_PER_REV = 200 * MICROSTEPS;   // 1.8 deg motor = 200 full steps

// Time for each half of the step pulse (microseconds).
// Full step period = 2 * STEP_DELAY_US. 500 us -> 1 ms/step -> ~18.75 RPM at 1/16.
const unsigned int STEP_DELAY_US = 500;

void stepMotor(long steps, bool clockwise) {
  digitalWrite(PIN_DIR, clockwise ? HIGH : LOW);
  delayMicroseconds(5);  // DIR setup time
  for (long i = 0; i < steps; i++) {
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(STEP_DELAY_US);
    digitalWrite(PIN_STEP, LOW);
    delayMicroseconds(STEP_DELAY_US);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_MS1, OUTPUT);
  pinMode(PIN_MS2, OUTPUT);

  // Left as inputs: not needed for a STEP/DIR test.
  // A5 (PDN_UART) is left high-impedance so it doesn't fight the driver's pin.
  pinMode(PIN_DIAG, INPUT);
  pinMode(PIN_INDEX, INPUT);
  pinMode(PIN_UART, INPUT);

  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, LOW);

  // 1/16 microstepping
  digitalWrite(PIN_MS1, HIGH);
  digitalWrite(PIN_MS2, HIGH);

  delay(1000);
  Serial.println("TMC2209 test starting");
}

void loop() {
  Serial.println("One revolution clockwise");
  stepMotor(STEPS_PER_REV, true);
  delay(1000);

  Serial.println("One revolution counter-clockwise");
  stepMotor(STEPS_PER_REV, false);
  delay(1000);
}
