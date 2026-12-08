#include <Adafruit_TinyUSB.h>
#include <TMCStepper.h>

// TMC2209 + NEMA 17 (42BYGH40-A-24DH)
// Adafruit Feather, TMC2209

// Pin definitions
#define EN_PIN          6
#define DIR_PIN         13    // Direction
#define STEP_PIN        12    // Step pulse
#define STOPSTARTBTN_PIN     11
#define REVERSEBTN_PIN  10

// Hardware UART
#define SERIAL_PORT     Serial1

// TMC2209 Config
#define DRIVER_ADDRESS  0b00  // TMC2209 Driver address (MS1 = LOW, MS2 = LOW)
#define R_SENSE         0.05f // 0.05 Ohm sense resistor standard  
#define MOTOR_CURRENT   900
#define MICROSTEPS      16

// Motor Step Speed
#define STEP_HIGH_US    400
#define STEP_LOW_US     300

// button debounce
#define DEBOUNCE_MS     40

// Init TMC2209 driver
TMC2209Stepper driver(&SERIAL_PORT, R_SENSE, DRIVER_ADDRESS);

// motor state
bool bMotorOn = false;
uint8_t uCurrentDir = 1;
bool bChangingDir = false;

// Track position
int   iCurrentStepPos = 0; // current step pos in cycle range
const  int STEP_RANGE = 10000; // about 840 steps/cm, track is 12.5 cm of usable distance, 

// Btn debounce vars
bool bStartLastReading = LOW; // most recent reading
bool bStartStableState = LOW; // last accepted stable state
unsigned long uStartDebounceTime = 0; // when last changed

bool bReverseLastReading = LOW; // most recent reading
bool bReverseStableState = LOW; // last accepted stable state
unsigned long uReverseDebounceTime = 0; // when last changed

bool buttonPressed(
  uint8_t pin, 
  bool &lastReading, 
  bool &stableState, 
  unsigned long &lastDebounceTime
){
  bool reading = digitalRead(pin);
  if(reading != lastReading) {
    lastDebounceTime = millis();
    lastReading = reading;
  }
  if((millis() - lastDebounceTime) >= DEBOUNCE_MS){
    if (reading != stableState) {
      stableState = reading;
      if (stableState == HIGH) {
        return true;
      }
    }
  }
  return false;
}

void setup() {
  Serial.begin(115200);
 // Wait for USB Serial Monitor connection
    while (!Serial) {
        delay(10);
    }

  SERIAL_PORT.begin(115200);

  // config motor control pins
  pinMode(EN_PIN, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);

  // buttons
  pinMode(STOPSTARTBTN_PIN, INPUT_PULLDOWN);
  pinMode(REVERSEBTN_PIN, INPUT_PULLDOWN);

  // start conditions
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, uCurrentDir);

  // Enable driver hardware
  digitalWrite(EN_PIN,LOW);

  // Init TMC2209
  driver.begin();

  // Config motor driver
  driver.toff(5);  // Enable driver in software
  driver.rms_current(MOTOR_CURRENT);  // Set motor RMS current to 600mA
  driver.microsteps(MICROSTEPS);  // set microsteps to 1/16
  driver.pwm_autoscale(true); // Needed for StealthChop silent mode
  driver.en_spreadCycle(false); // false = StealthChop (Silent), true = SpreadCycle (high torque)

  // Check UART Comm
  Serial.println("TMC2209 Initialization");
  Serial.print("Driver connection status (0 = OK): ");
  Serial.println(driver.test_connection());
  Serial.print("Configured RMS Current (mA): ");
  Serial.println(driver.rms_current());
  Serial.print("Configured Microsteps: ");
  Serial.println(driver.microsteps());
  Serial.println("Motor stopped. Press START to begin.");
  Serial.print("RMS current");
  Serial.println(driver.rms_current());
}

void loop() {
  // start/stop btn
  if(buttonPressed(STOPSTARTBTN_PIN, bStartLastReading, bStartStableState, uStartDebounceTime)) {
    bMotorOn = !bMotorOn;
    if(bMotorOn){
      Serial.println("MOTOR STARTED");
    }
    else{
      Serial.print("MOTOR STOPPED at: ");
      Serial.println(iCurrentStepPos);
      digitalWrite(STEP_PIN,LOW);
    }
  }

  // reverse button
  if(buttonPressed(REVERSEBTN_PIN, bReverseLastReading,bReverseStableState,uReverseDebounceTime)){
    uCurrentDir = !uCurrentDir;
    digitalWrite(DIR_PIN, uCurrentDir);
    Serial.print("Direction reversed. DIR = ");
    Serial.println(uCurrentDir);
  }

  if(bMotorOn){
    if(uCurrentDir ==1 && iCurrentStepPos >= STEP_RANGE){
      uCurrentDir = 0;
      digitalWrite(DIR_PIN,uCurrentDir);
      delayMicroseconds(5);
      Serial.println("Upper limit reached, reversing.");
    }
    else if(uCurrentDir ==0 && iCurrentStepPos <= 0){
      uCurrentDir = 1;
      digitalWrite(DIR_PIN,uCurrentDir);
      delayMicroseconds(5);
      Serial.println("Lower limit reached, reversing.");
    }

    // step motor
    digitalWrite(STEP_PIN,HIGH);
    delayMicroseconds(STEP_HIGH_US);

    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(STEP_LOW_US);

    if(uCurrentDir == 1){
      iCurrentStepPos++;
    }
    else{
      iCurrentStepPos--;
    }
  }
}

