// src/imu.h
#pragma once
#include <Arduino.h>
#include <Wire.h>

struct ImuVeri {
  bool adxlOk = false;
  bool itgOk  = false;
  bool hmcOk  = false;
  float ax = NAN, ay = NAN, az = NAN;
  float gx = NAN, gy = NAN, gz = NAN;
  float mx = NAN, my = NAN, mz = NAN, heading = NAN;
};

class Gy85Imu {
public:
  void begin(TwoWire* bus);
  void update(ImuVeri &out);
  bool adxlBulundu() const { return _adxlOk; }
  bool itgBulundu() const { return _itgOk; }
  bool hmcBulundu() const { return _hmcOk; }

private:
  TwoWire* _wire = &Wire2;
  bool _adxlOk = false;
  bool _itgOk  = false;
  bool _hmcOk  = false;

  bool initAdxl();
  bool initItg();
  bool initHmc();
};
