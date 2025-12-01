#include <Arduino.h>
#include <LSM6DS3.h>
#include <Wire.h>
#include "BLEDevice.h"
#include "BLEScan.h"
#include "BLEAdvertisedDevice.h"


#include <ESP32Servo.h>

Servo servoX;
Servo servoY;
const int pinServoX = 4; // 
const int pinServoY = 5;

// BLE configuration
#define XIAO_DEVICE_NAME "XIAO-IMU"
#define SERVICE_UUID "180F"
#define DATA_CHAR_UUID "2A19"

// Global variables for BLE
BLEScan* bleScan;
BLEClient* bleClient = nullptr;
BLERemoteCharacteristic* dataChar = nullptr;
bool xiaoConnected = false;

// Global variables for IMU data
float accel_x = 0, accel_y = 0, accel_z = 0;
float gyro_x = 0, gyro_y = 0, gyro_z = 0;
unsigned long lastReadTime = 0;
unsigned long dataCount = 0;

void setup() {
  Serial.begin(9600);
  delay(2000);

  BLEDevice::init("Bridge-ESP32");
  bleScan = BLEDevice::getScan();
  bleScan->setActiveScan(true);
  bleScan->setInterval(100);
  bleScan->setWindow(99);

  Serial.println("Setup complete - scanning for XIAO IMU");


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
  servoX.attach(pinServoX, 0, 3000);
  servoY.attach(pinServoY, 0, 3000);
  
  // Initialize servos to center position
  servoX.write(0);
  servoY.write(0);
  delay(500);
  servoX.write(180);
  servoY.write(180);
  delay(500);
  servoX.write(90);
  servoY.write(90);
}

void loop() {
  if (!xiaoConnected) {
    scanForXIAO();
    delay(5000);
  } else {
    // Check connection status
    if (bleClient && !bleClient->isConnected()) {
      xiaoConnected = false;
      Serial.println("Disconnected from XIAO");
      return;
    }

    // Read IMU data every 100ms (10Hz)
    if (millis() - lastReadTime >= 20) {
      readIMUData();
      lastReadTime = millis();
    }

    // YOUR MAIN LOOP CODE GOES HERE
    // You can access the current IMU values anytime:
    // accel_x, accel_y, accel_z (accelerometer)
    // gyro_x, gyro_y, gyro_z (gyroscope)
    

  }

  delay(10); // Small delay to prevent overwhelming the system
}

void readIMUData() {
  if (dataChar && dataChar->canRead()) {
    String value = dataChar->readValue();
    
    if (value.length() >= 24) {
      uint8_t* data = (uint8_t*)value.c_str();
      
      // Extract accelerometer data
      memcpy(&accel_x, &data[0], 4);
      memcpy(&accel_y, &data[4], 4);
      memcpy(&accel_z, &data[8], 4);
      memcpy(&gyro_x, &data[12], 4);
      memcpy(&gyro_y, &data[16], 4);
      memcpy(&gyro_z, &data[20], 4);
      
     
      
      // Print live data stream (comment out if too much output)
      Serial.print(" - A: ");
      Serial.print(accel_x, 3); Serial.print(", ");
      Serial.print(accel_y, 3); Serial.print(", ");
      Serial.print(accel_z, 3);
      Serial.print(" | G: ");
      Serial.print(gyro_x, 2); Serial.print(", ");
      Serial.print(gyro_y, 2); Serial.print(", ");
      Serial.println(gyro_z, 2);
//
      float radX = atan2(abs(accel_x), accel_z);
      float radY = atan2(abs(accel_y), accel_z);
      int degX = radX * 180.0/ PI;
      int degY = radY * 180.0/ PI;
      degX = constrain(degX, 0, 180);
      degY = constrain(degY, 0, 180);

      writeServos(servoX, servoY, degX, degY);
    }
  }
}





void scanForXIAO() {
  Serial.println("Scanning for XIAO device...");

  BLEScanResults* foundDevices = bleScan->start(5, false);

  for (int i = 0; i < foundDevices->getCount(); i++) {
    BLEAdvertisedDevice device = foundDevices->getDevice(i);

    if (device.getName() == XIAO_DEVICE_NAME) {
      Serial.print("Found XIAO! RSSI: ");
      Serial.println(device.getRSSI());
      connectToXIAO(&device);
      break;
    }
  }
  
  bleScan->clearResults();
}

void connectToXIAO(BLEAdvertisedDevice* device) {
  Serial.print("Connecting to XIAO via BLE... ");

  bleClient = BLEDevice::createClient();

  if (bleClient->connect(device)) {
    Serial.println("Connected!");
    xiaoConnected = true;

    BLERemoteService* service = bleClient->getService(SERVICE_UUID);
    if (service) {
      dataChar = service->getCharacteristic(DATA_CHAR_UUID);

      if (dataChar) {
        Serial.println("Found IMU data characteristic - ready to read!");
        Serial.println("Starting IMU data stream...");
      } else {
        Serial.println("ERROR: IMU characteristic not found!");
        xiaoConnected = false;
      }
    } else {
      Serial.println("ERROR: IMU service not found!");
      xiaoConnected = false;
    }
  } else {
    Serial.println("Connection failed");
    xiaoConnected = false;
  }
}

void writeServos(Servo &servoX_fn, Servo &servoY_fn, int angX, int angY){
  servoX_fn.write(angX);
  servoY_fn.write(angY);
  return;
}
