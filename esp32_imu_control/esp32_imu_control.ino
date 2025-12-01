/*
 * Ryan Siegel
 * University of Vermont
 * Department of Biomedical Engineering
 * CMPE 3815: Microcontroller Systems
 * 2025 NOV 12
 * The purpose of this script is to:
 * Receive ESP-NOW data and control servos wirelessly
 * 
 * The hardware set-up is:
 * Servo X on pin 32, Servo Y on pin 33
 * 
 * Other General Notes:
 * Fixed for ESP32 Arduino Core 3.3.2 compatibility
 */

// INIT ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
#include <ESP32Servo.h>
#include <esp_now.h>
#include "WiFi.h"
#include <Arduino.h>

// declare servo
Servo servoX;
Servo servoY;
const int pinServoX = 32; 
const int pinServoY = 33;
const int btnPin1 = 26;
const int btnPin2 = 27;
long tNow = millis();
long tPrev = millis();
float kinematicsX[3];
float kinematicsX_prev[3];
float kinematicsY[3];
float kinematicsY_prev[3];

// Structure to receive data - must match sender
typedef struct struct_message {
  int ax;
  int ay;
  int az;
  int gx;
  int gy;
  int gz;
} struct_message;
struct_message myData;

// Parse Data from BT
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
}

//// FIXED: Simplified MAC address function
//void printMacAddress() {
//  Serial.print("Device MAC Address: ");
//  Serial.println(WiFi.macAddress());
//}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP-NOW Servo Controller...");
  

 
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
 
  // Register callback with correct signature
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("ESP-NOW initialized successfully");

  // Initialize servo system
  analogReadResolution(12);


  // set ESP32 PWM settings for Servo
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // set PWM frequency
  servoX.setPeriodHertz(50);
  servoY.setPeriodHertz(50);

  // attach servo 
  servoX.attach(pinServoX, 500, 2500);// change PWM pulses
  servoY.attach(pinServoY, 500, 2500);
  
  // Test servo range
  servoX.write(0);
  servoY.write(0);
  delay(500);
  servoX.write(90);
  servoY.write(90);
  
  Serial.println("Setup complete - ready to receive commands");
  pinMode(btnPin1, INPUT_PULLUP);
  pinMode(btnPin2, INPUT_PULLUP);
}

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void writeServos(Servo &servoX_fn, Servo &servoY_fn, int angX, int angY){
  // make sure angle given is in range
  angX = constrain(angX, 0, 180);
  angY = constrain(angY, 0, 180);

  // write angles to servo
  servoX_fn.write(angX);
  servoY_fn.write(angY);
  return;
}

float convertIMU(int bits, float scale){
  // convert gyro/accel from ints to float on imu scale
  float value = bits / 32767 * scale;
  return value;
}

int angle(float x, float y){
//  /convert accels to angle in degs
  float angRad = atan2(x, y);
  int angDeg = angRad * 180.0 / PI;
  return angDeg;
}

byte button_debounce(int pin, bool prior) {
  bool currentVal = digitalRead(pin);
  if (currentVal != prior) {
    delay(10); // wait for bounce
    currentVal = digitalRead(pin);
  }
  return currentVal;
}

void moveAxis(float kinematics[3], float kinematics_prev[3], long dt){
    // get speed
    kinematics[1] = kinematics_prev[1] + kinematics[0] * dt;

    // get pos
    kinematics[2] = kinematics_prev[2] + kinematics[1] * dt;
    
    // store 
    kinematics_prev[1] = kinematics[1];
    kinematics_prev[2] = kinematics[2];
  
    return;
}


// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  // Get data from ESP-NOW
  float aScale = 2;
  float gScale = 250;
  float ax = convertIMU(myData.ax, aScale);
  float ay = convertIMU(myData.ay, aScale);
  float az = convertIMU(myData.az, aScale);
  float gx = convertIMU(myData.gx, gScale);
  float gy = convertIMU(myData.gy, gScale);
  float gz = convertIMU(myData.gz, gScale);
  tNow = millis();
  
//  // basic convert accelero to angle
//  int degX = angle(ax, az) ;
//  int degY = angle(ay, az) ;

  // get pos
  long dt = tNow - tPrev;
  moveAxis(kinematicsX, kinematicsX_prev, dt);
  moveAxis(kinematicsY, kinematicsY_prev, dt);
  
  

  

   // Update servo positions
  writeServos(servoX, servoY, kinematicsX[2], kinematicsY[2]);

  // Debug output
  Serial.print(ax); Serial.print(", "); 
  Serial.print(ay); Serial.print(", "); 
  Serial.print(az); Serial.print(", "); 
  Serial.print(gx); Serial.print(", "); 
  Serial.print(gy); Serial.print(", "); 
  Serial.println(gz); 

//  Serial.print(" | Servo X: "); Serial.print(degX);/
//  Serial.print(" | Servo Y: "); Serial.println(degY);/

  
  delay(10); // Small delay to prevent overwhelming the system



  // user-set the servo lims
  static int angXmin = 0;
  static int angXmax = 180;
  static int angYmin = 0;
  static int angYmax = 180;
  btnVal1 = button_debounce(btnPin1, 1);
  btnVal2 = button_debounce(btnPin2, 1);
  static int servoSetState = 0;

  // double button press changes between 0 (no servo), 1 set servox, 2 set servoy
  if (!btnVal1 && !btnVal2){
    servoSetState++;
    if (servoSetState > 2) servoSetState = 0;
  }
  static int calLookAt = 4000;
  static int calLookAway = 3500;
  
  switch (servoSetState){
    case 0:
      break;
    case 1:
      if (!btnVal1 && btnVal2){ 
        angXmin = degX;
      }
      else if (btnVal1 && !btnVal2){
        angXmin = degX;
      }
    case 2:
      if (!btnVal1 && btnVal2){ 
        angYmin = degY;
      }
      else if (btnVal1 && !btnVal2){
        angYmin = degY;
      }

  }
  tPrev = millis();
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
