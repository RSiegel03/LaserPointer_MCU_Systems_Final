#include <Arduino.h>
#include <LSM6DS3.h>
#include <Wire.h>
#include "BLEDevice.h"
#include "BLEScan.h"
#include "BLEAdvertisedDevice.h"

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
    if (millis() - lastReadTime >= 100) {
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
