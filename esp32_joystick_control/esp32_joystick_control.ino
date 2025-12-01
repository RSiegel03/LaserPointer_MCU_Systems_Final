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

Servo servoX;
Servo servoY;
const int pinServoX = 32; 
const int pinServoY = 33;

// Structure to receive data - must match sender
typedef struct struct_message {
  int xpos;
  int ypos;
  int button;
} struct_message;

struct_message myData;

// FIXED: Correct callback function signature for ESP32 Arduino Core 3.x
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
  
  // Optional: Print received data for debugging
  Serial.print("Received - X: ");
  Serial.print(myData.xpos);
  Serial.print(", Y: ");
  Serial.print(myData.ypos);
  Serial.print(", Button: ");
  Serial.println(myData.button);
}

// FIXED: Simplified MAC address function
void printMacAddress() {
  Serial.print("Device MAC Address: ");
  Serial.println(WiFi.macAddress());
}

// SETUP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP-NOW Servo Controller...");
  
  // Initialize WiFi and ESP-NOW first
  WiFi.mode(WIFI_STA);
  printMacAddress();
 
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
 
  // FIXED: Register callback with correct signature
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("ESP-NOW initialized successfully");

  // Initialize servo system
  analogReadResolution(12);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  
  servoX.setPeriodHertz(50);
  servoY.setPeriodHertz(50);
  
  servoX.attach(pinServoX, 500, 2500);
  servoY.attach(pinServoY, 500, 2500);
  
  // Test servo range
  Serial.println("Testing servos...");
  servoX.write(0);
  servoY.write(0);
  delay(500);
  servoX.write(90);
  servoY.write(90);
  
  Serial.println("Setup complete - ready to receive commands");
}

// FUNCTIONS ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void writeServos(Servo &servoX_fn, Servo &servoY_fn, int angX, int angY){
  servoX_fn.write(angX);
  servoY_fn.write(angY);
  return;
}

// LOOP ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+=== ===+===
void loop() {
  // Get data from ESP-NOW (updated in callback)
  int potXVal = myData.xpos;
  int potYVal = myData.ypos;
  int buttonVal = myData.button;

  // Joystick processing parameters
  const int potCenter = 2048;  // Center value for 12-bit ADC (4096/2)
  const int potDeadzone = 2045; // Deadzone around center
  const int potLo = potCenter - potDeadzone;
  const int potHi = potCenter + potDeadzone;
  
  static int degY = 90;
  static int degX = 90;
  
  int degStep = 2; // Smaller step for smoother movement

  // Only update servo positions periodically for smoother movement
 

  
  // Process joystick input
  if (potXVal < potLo) degX += degStep;
  else if (potXVal > potHi) degX -= degStep;
  if (potYVal < potLo) degY -= degStep;
  else if (potYVal > potHi) degY += degStep;
  
  degX = constrain(degX, 0, 180);
  degY = constrain(degY, 0, 180);

  // Handle button press (assuming button = 1 when pressed)
  if (buttonVal != 1) {
    degY = 90;  // Center position
    degX = 90;
    Serial.println("Button pressed - centering servos");
  }

   // Update servo positions
  writeServos(servoX, servoY, degX, degY);

  // Debug output
  Serial.print("Raw X: "); Serial.print(potXVal);
  Serial.print(" | Raw Y: "); Serial.print(potYVal);
  Serial.print(" | Button: "); Serial.print(buttonVal);
  Serial.print(" | Servo X: "); Serial.print(degX);
  Serial.print(" | Servo Y: "); Serial.println(degY);
  
  delay(10); // Small delay to prevent overwhelming the system
}

// ===+=== ===+=== ===+=== ===+=== ===+=== END OF SKETCH ===+=== ===+=== ===+=== ===+=== ===+===
