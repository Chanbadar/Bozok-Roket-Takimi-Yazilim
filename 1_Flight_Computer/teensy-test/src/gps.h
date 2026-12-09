// src/gps.h
#pragma once
#include <Arduino.h>

struct GpsVeri {
  unsigned long gelenBayt = 0;
  bool konumGecerli = false;
  float enlem = 0.0f;
  float boylam = 0.0f;
  float irtifa = 0.0f;
  int uyduSayisi = 0;
  int fixDurumu = 0;
  char utcZaman[12] = "--:--:--";
  char sonCumle[128] = "";
};

class GpsModul {
public:
  void begin(HardwareSerialIMXRT &port, uint32_t baud);
  void poll();
  const GpsVeri &veri() const { return _veri; }

private:
  HardwareSerialIMXRT* _port = &Serial1;
  GpsVeri _veri;
  char _buf[128] = "";
  int _idx = 0;

  void karakterIsle(char c);
  void cumleParse(char* cumle);
  static float koordinatDonustur(const char* hamStr, char yon);
};
