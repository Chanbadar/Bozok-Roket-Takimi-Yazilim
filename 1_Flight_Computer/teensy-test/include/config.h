#pragma once
#include <Arduino.h>

#define GPS_PORT Serial1
constexpr uint32_t SERIAL_BAUD_RATE = 115200;
constexpr uint32_t GPS_BAUD_RATE    = 115200;
constexpr uint32_t I2C_CLOCK_HZ     = 400000;
constexpr uint32_t TELEMETRY_MS     = 1000;
constexpr int PIN_LED               = 13;

constexpr uint8_t ADXL345_ADDR  = 0x53;
constexpr uint8_t ITG3205_ADDR  = 0x68;
constexpr uint8_t HMC5883L_ADDR = 0x1E;
