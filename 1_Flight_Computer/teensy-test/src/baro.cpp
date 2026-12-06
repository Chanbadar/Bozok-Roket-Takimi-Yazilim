// src/baro.cpp
#include "baro.h"
#include <math.h>

void baroHatKaydet(TwoWire* bus, const char* hatAdi, uint8_t addr, BaroCihaz &b1, BaroCihaz &b2) {
  if (addr != 0x77 && addr != 0x76) return;
  if (!b1.aktif) {
    b1.aktif = true;
    b1.bus = bus;
    b1.hatAdi = hatAdi;
    b1.addr = addr;
  } else if (!b2.aktif && !(b1.bus == bus && b1.addr == addr)) {
    b2.aktif = true;
    b2.bus = bus;
    b2.hatAdi = hatAdi;
    b2.addr = addr;
  }
}

bool baroBaslat(BaroCihaz &baro) {
  if (!baro.aktif) return false;

  baro.bus->beginTransmission(baro.addr);
  baro.bus->write(0x1E);
  if (baro.bus->endTransmission() != 0) return false;
  delay(15);

  for (uint8_t i = 1; i <= 6; i++) {
    baro.bus->beginTransmission(baro.addr);
    baro.bus->write(0xA0 + (i * 2));
    if (baro.bus->endTransmission() != 0) return false;

    baro.bus->requestFrom(baro.addr, (uint8_t)2);
    if (baro.bus->available() < 2) return false;
    baro.C[i] = (baro.bus->read() << 8) | baro.bus->read();
  }

  if (baro.C[1] == 0 || baro.C[1] == 0xFFFF) return false;

  float toplam = 0.0f;
  int sayac = 0;
  for (int i = 0; i < 10; i++) {
    BaroOkuma tmp;
    if (baroOku(baro, tmp)) {
      toplam += tmp.basinc;
      sayac++;
    }
    delay(15);
  }
  if (sayac > 0) baro.yerBasinci = toplam / sayac;
  return true;
}

bool baroOku(BaroCihaz &baro, BaroOkuma &out) {
  out.ok = false;
  if (!baro.aktif) return false;

  baro.bus->beginTransmission(baro.addr);
  baro.bus->write(0x48);
  if (baro.bus->endTransmission() != 0) return false;
  delay(10);

  baro.bus->beginTransmission(baro.addr);
  baro.bus->write(0x00);
  if (baro.bus->endTransmission() != 0) return false;
  baro.bus->requestFrom(baro.addr, (uint8_t)3);
  if (baro.bus->available() < 3) return false;
  uint32_t D1 = ((uint32_t)baro.bus->read() << 16) |
                ((uint32_t)baro.bus->read() << 8)  |
                (uint32_t)baro.bus->read();

  baro.bus->beginTransmission(baro.addr);
  baro.bus->write(0x58);
  if (baro.bus->endTransmission() != 0) return false;
  delay(10);

  baro.bus->beginTransmission(baro.addr);
  baro.bus->write(0x00);
  if (baro.bus->endTransmission() != 0) return false;
  baro.bus->requestFrom(baro.addr, (uint8_t)3);
  if (baro.bus->available() < 3) return false;
  uint32_t D2 = ((uint32_t)baro.bus->read() << 16) |
                ((uint32_t)baro.bus->read() << 8)  |
                (uint32_t)baro.bus->read();

  int64_t dT = (int64_t)D2 - ((int64_t)baro.C[5] << 8);
  int64_t TEMP = 2000 + ((dT * (int64_t)baro.C[6]) >> 23);
  int64_t OFF  = ((int64_t)baro.C[2] << 16) + ((dT * (int64_t)baro.C[4]) >> 7);
  int64_t SENS = ((int64_t)baro.C[1] << 15) + ((dT * (int64_t)baro.C[3]) >> 8);

  if (TEMP < 2000) {
    int64_t T2 = (dT * dT) >> 31;
    int64_t diff1 = TEMP - 2000;
    int64_t OFF2  = (5 * diff1 * diff1) >> 1;
    int64_t SENS2 = (5 * diff1 * diff1) >> 2;
    if (TEMP < -1500) {
      int64_t diff2 = TEMP + 1500;
      OFF2  += 7 * diff2 * diff2;
      SENS2 += (11 * diff2 * diff2) >> 1;
    }
    TEMP -= T2;
    OFF  -= OFF2;
    SENS -= SENS2;
  }

  int64_t P = (((D1 * SENS) >> 21) - OFF) >> 15;
  out.sicaklik = TEMP / 100.0f;
  out.basinc   = P / 100.0f;
  out.irtifa   = 44330.0f * (1.0f - powf(out.basinc / baro.yerBasinci, 0.190295f));
  out.ok = true;
  return true;
}
