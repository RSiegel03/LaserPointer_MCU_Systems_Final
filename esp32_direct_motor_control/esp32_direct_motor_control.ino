/*
 * Ryan Siegel
 * University of Vermont
 * Department of Biomedical Engineering
 * CMPE 3815: Microcontroller Systems
 * 2025 AUG 29
 * The purpose of this script is to:
 * 
 * The hardware set-up is:
 * 
 * Other General Notes for me:
 * 
 */

// INIT ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
#include "Arduino.h"
#include <ESP32Servo.h>
#include <esp_now.h>

Servo servoX;
Servo servoY;
const int pinPotX = 36;
const int pinPotY = 39;
const int pinServoX = 32; // 
const int pinServoY = 33;
const int pinSw = 16;





// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);



  pinMode(pinPotX, INPUT);
  pinMode(pinPotY, INPUT);
  pinMode(pinSw, INPUT_PULLUP);

    // Set ADC resolution to 10-bit for compatibility with your ranges
  analogReadResolution(12);

    // Configure servos with proper frequency and pulse width
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  
  servoX.setPeriodHertz(50);    // Standard 50Hz servo frequency
  servoY.setPeriodHertz(50);    // Standard 50Hz servo frequency
  
  // Attach servos with min/max pulse widths (1000-2000 microseconds)
  servoX.attach(pinServoX, 500, 2500);
  servoY.attach(pinServoY, 500, 2500);
  
  // Initialize servos to center position
  servoX.write(0);
  servoY.write(0);
  delay(100);
  servoX.write(180);
  servoY.write(180);
  delay(100);
  servoX.write(90);
  servoY.write(90);
  
  

  
}


// Fns ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
byte button_debounce(int pin, bool prior) {
  bool currentVal = digitalRead(pin);
  if (currentVal != prior) {
    delay(10); // wait for bounce
    currentVal = digitalRead(pin);
  }
  return currentVal;
}



void writeServos(Servo &servoX_fn, Servo &servoY_fn, int angX, int angY){
  servoX_fn.write(angX);
  servoY_fn.write(angY);
  return;
}




// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  // Joystick inputs
  const int potCenter = 2048;  // Center value for 12-bit ADC (4096/2)
  const int potDeadzone = 1024; // Deadzone around center
  const int potLo = potCenter - potDeadzone;
  const int potHi = potCenter + potDeadzone;
  
  static int degY = 90;
  static int degX = 90;
  int degStep = 5;
  
  int potXVal = analogRead(pinPotX);
  int potYVal = analogRead(pinPotY);

  if (potXVal < potLo) degX-=degStep;
  else if (potXVal >potHi) degX+=degStep;
  if (potYVal < potLo) degY-=degStep;
  else if (potYVal >potHi) degY+=degStep;
  
  degX = constrain(degX, 0, 180);
  degY = constrain(degY, 0, 180);
  

  // button inputs
  bool buttonVal = button_debounce(pinSw, 1);

  if (!buttonVal){
     degY = 0;
     degX = 0;
     writeServos(servoX, servoY, degX, degY);
     delay(20);
  }


  

  writeServos(servoX, servoY, degX, degY);
  

//
  Serial.print("Raw X: "); Serial.print(potXVal);
  Serial.print(" | Raw Y: "); Serial.print(potYVal);
  Serial.print(" | Servo X: "); Serial.print(degX);
  Serial.print(" | Servo Y: "); Serial.println(degY);



  
  


  

}




// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
