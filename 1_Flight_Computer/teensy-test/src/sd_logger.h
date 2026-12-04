// src/sd_logger.h
#pragma once
#include <Arduino.h>

class SdLogger {
public:
  bool begin();
  void satirYaz(const char* csvSatir);
  void sonSatirlariYazdir(int adet = 5);
  bool hazir() const { return _hazir; }
  const char* dosyaAdi() const { return _dosyaAdi; }
  unsigned long yazilanSatir() const { return _satirSayisi; }
  uint32_t dosyaBoyutu() const { return _boyut; }

private:
  bool _hazir = false;
  char _dosyaAdi[32] = "log_000.csv";
  unsigned long _satirSayisi = 0;
  uint32_t _boyut = 0;
  unsigned long _sonFlushMs = 0;
};
