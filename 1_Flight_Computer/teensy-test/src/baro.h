// src/baro.h
#pragma once
#include <Arduino.h>
#include <Wire.h>

struct BaroCihaz {
  bool aktif = false;
  TwoWire* bus = &Wire;
  const char* hatAdi = "Wire";
  uint8_t addr = 0x77;
  uint16_t C[7] = {0};
  float yerBasinci = 1013.25f;
};

struct BaroOkuma {
  bool ok = false;
  float sicaklik = NAN;
  float basinc = NAN;
  float irtifa = NAN;
};

void baroHatKaydet(TwoWire* bus, const char* hatAdi, uint8_t addr, BaroCihaz &b1, BaroCihaz &b2);
bool baroBaslat(BaroCihaz &baro);
bool baroOku(BaroCihaz &baro, BaroOkuma &out);
