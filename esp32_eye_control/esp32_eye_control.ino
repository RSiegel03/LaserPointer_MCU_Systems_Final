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
#include <WiFi.h>
#include <Arduino.h>

// declare servo
Servo servoX;
Servo servoY;
const int pinServoX = 32; 
const int pinServoY = 33;
const int btnPin1 = 26;
const int btnPin2 = 27;
const int ANGMIN = 0;
const int ANGMAX = 180;

// Structure to receive data - must match sender
typedef struct struct_message {
  int lt;
  int rt;
  int up;
  int dn;
} struct_message;
struct_message myData;

// Parse Data from BT
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
}


// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP-NOW Servo Controller...");
  
  // Initialize WiFi and ESP-NOW first
  WiFi.mode(WIFI_STA);
//  printMacAddress();
 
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
}

byte button_debounce(int pin, bool prior) {
  bool currentVal = digitalRead(pin);
  if (currentVal != prior) {
    delay(10); // wait for bounce
    currentVal = digitalRead(pin);
  }
  return currentVal;
}

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void writeServos(Servo &servo, int ang, int angMax, int angMin){
  // make sure angle given is in range
  angMax = max(ANGMAX, angMax);
  angMin = min(ANGMIN, angMin);

  // write angles to servo
  servo.write(ang);
  return;
}




// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  // Get data from ESP-NOW
  float lt = myData.lt;
  float rt = myData.rt;
  float up = myData.up;
  float dn = myData.dn;


  static int degX = 90;
  static int degY = 90;
  


  
  delay(10); // Small delay to prevent overwhelming the system


  // user-set the servo lims
  static int angXmin = 0;
  static int angXmax = 180;
  static int angYmin = 0;
  static int angYmax = 180;
  static int calLookAt = 4000;
  static int calLookAway = 3500;
  bool btnVal1 = button_debounce(btnPin1, 1);
  bool btnVal2 = button_debounce(btnPin2, 1);
  static int servoSetState = 0;

  // double button press changes between 0 (no servo), 1 set servox, 2 set servoy, 3 set tols
  if (!btnVal1 && !btnVal2){
    servoSetState++;
    if (servoSetState > 3) servoSetState = 0;
  }
  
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
    case 3:
      if (!btnVal1 && btnVal2){ 
        calLookAway = lt;
      }
      else if (btnVal1 && !btnVal2){
        calLookAt = lt;
      }
  }

  float activatePercent = 0.9;
  int activate = activatePercent * (calLookAt - calLookAway) + calLookAway;



  int degStep = 1;

  if (lt > activate) degX+= degStep;
  if (rt > activate) degX-= degStep;
  if (up > activate) degY+= degStep;
  if (dn > activate) degY-= degStep;


  

  Serial.print(lt); Serial.print(", ");
  Serial.print(rt); Serial.print(", ");
  Serial.print(up); Serial.print(", ");
  Serial.print(dn);

  Serial.print(" | Servo X: "); Serial.print(degX);
  Serial.print(" | Servo Y: "); Serial.println(degY);


  writeServos(servoX, degX, angXmax, angXmin);
  writeServos(servoY, degY, angYmax, angYmin);







  
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
