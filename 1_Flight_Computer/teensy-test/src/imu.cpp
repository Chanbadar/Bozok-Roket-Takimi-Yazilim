// src/imu.cpp
#include "imu.h"
#include "../include/config.h"
#include <math.h>

void Gy85Imu::begin(TwoWire* bus) {
  _wire = bus ? bus : &Wire2;
  _adxlOk = initAdxl();
  _itgOk  = initItg();
  _hmcOk  = initHmc();
}

bool Gy85Imu::initAdxl() {
  _wire->beginTransmission(ADXL345_ADDR);
  _wire->write(0x00);
  if (_wire->endTransmission() != 0) return false;
  _wire->requestFrom(ADXL345_ADDR, (uint8_t)1);
  if (!_wire->available() || _wire->read() != 0xE5) return false;

  _wire->beginTransmission(ADXL345_ADDR);
  _wire->write(0x2D);
  _wire->write(0x08);
  _wire->endTransmission();

  _wire->beginTransmission(ADXL345_ADDR);
  _wire->write(0x31);
  _wire->write(0x0B);
  _wire->endTransmission();
  return true;
}

bool Gy85Imu::initItg() {
  _wire->beginTransmission(ITG3205_ADDR);
  _wire->write(0x3E);
  _wire->write(0x01);
  if (_wire->endTransmission() != 0) return false;

  _wire->beginTransmission(ITG3205_ADDR);
  _wire->write(0x16);
  _wire->write(0x18);
  _wire->endTransmission();
  return true;
}

bool Gy85Imu::initHmc() {
  _wire->beginTransmission(HMC5883L_ADDR);
  _wire->write(0x02);
  _wire->write(0x00);
  return (_wire->endTransmission() == 0);
}

void Gy85Imu::update(ImuVeri &out) {
  out.adxlOk = _adxlOk;
  out.itgOk  = _itgOk;
  out.hmcOk  = _hmcOk;

  if (_adxlOk) {
    _wire->beginTransmission(ADXL345_ADDR);
    _wire->write(0x32);
    _wire->endTransmission();
    _wire->requestFrom(ADXL345_ADDR, (uint8_t)6);
    if (_wire->available() >= 6) {
      int16_t rx = _wire->read() | (_wire->read() << 8);
      int16_t ry = _wire->read() | (_wire->read() << 8);
      int16_t rz = _wire->read() | (_wire->read() << 8);
      out.ax = rx * 0.0039f;
      out.ay = ry * 0.0039f;
      out.az = rz * 0.0039f;
    }
  }

  if (_itgOk) {
    _wire->beginTransmission(ITG3205_ADDR);
    _wire->write(0x1D);
    _wire->endTransmission();
    _wire->requestFrom(ITG3205_ADDR, (uint8_t)6);
    if (_wire->available() >= 6) {
      int16_t rx = (_wire->read() << 8) | _wire->read();
      int16_t ry = (_wire->read() << 8) | _wire->read();
      int16_t rz = (_wire->read() << 8) | _wire->read();
      out.gx = rx / 14.375f;
      out.gy = ry / 14.375f;
      out.gz = rz / 14.375f;
    }
  }

  if (_hmcOk) {
    _wire->beginTransmission(HMC5883L_ADDR);
    _wire->write(0x03);
    _wire->endTransmission();
    _wire->requestFrom(HMC5883L_ADDR, (uint8_t)6);
    if (_wire->available() >= 6) {
      int16_t rx = (_wire->read() << 8) | _wire->read();
      int16_t rz = (_wire->read() << 8) | _wire->read();
      int16_t ry = (_wire->read() << 8) | _wire->read();
      out.mx = (float)rx;
      out.my = (float)ry;
      out.mz = (float)rz;
      out.heading = atan2f(out.my, out.mx) * 180.0f / PI;
      if (out.heading < 0.0f) out.heading += 360.0f;
    }
  }
}
