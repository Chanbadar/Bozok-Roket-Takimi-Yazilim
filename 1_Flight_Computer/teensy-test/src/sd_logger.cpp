// src/sd_logger.cpp
#include "sd_logger.h"
#include <SD.h>

bool SdLogger::begin() {
  _satirSayisi = 0;
  _boyut = 0;

  if (!SD.begin(BUILTIN_SDCARD)) {
    _hazir = false;
    return false;
  }

  for (int i = 0; i < 1000; i++) {
    snprintf(_dosyaAdi, sizeof(_dosyaAdi), "log_%03d.csv", i);
    if (!SD.exists(_dosyaAdi)) break;
  }

  File f = SD.open(_dosyaAdi, FILE_WRITE);
  if (!f) {
    _hazir = false;
    return false;
  }

  f.println("ZamanMs,P1_hPa,T1_C,H1_m,P2_hPa,T2_C,H2_m,Ax_g,Ay_g,Az_g,Gx_dps,Gy_dps,Gz_dps,Mx,My,Mz,GpsBayt,GpsUtc,GpsUydu,GpsFix,Lat,Lng,GpsAlt_m");
  f.flush();
  _boyut = f.size();
  f.close();
  _hazir = true;
  return true;
}

void SdLogger::satirYaz(const char* csvSatir) {
  if (!_hazir) return;
  File f = SD.open(_dosyaAdi, FILE_WRITE);
  if (!f) return;

  if (f.println(csvSatir) > 0) {
    _satirSayisi++;
  }
  if (millis() - _sonFlushMs >= 1000) {
    f.flush();
    _sonFlushMs = millis();
  }
  _boyut = f.size();
  f.close();
}

void SdLogger::sonSatirlariYazdir(int adet) {
  if (!_hazir) {
    Serial.println("\n[SD KART KONTROL] SD kart hazir degil.");
    return;
  }

  File f = SD.open(_dosyaAdi, FILE_READ);
  if (!f) return;

  _boyut = f.size();
  uint32_t ofset = (_boyut > 2048) ? (_boyut - 2048) : 0;
  f.seek(ofset);

  String tampon;
  while (f.available()) tampon += (char)f.read();
  f.close();

  String satirlar[16];
  int toplam = 0, bas = 0;
  for (int i = 0; i < (int)tampon.length(); i++) {
    if (tampon[i] == '\n') {
      String s = tampon.substring(bas, i);
      s.trim();
      if (s.length() > 0) {
        if (toplam < 16) satirlar[toplam++] = s;
        else {
          for (int k = 1; k < 16; k++) satirlar[k - 1] = satirlar[k];
          satirlar[15] = s;
        }
      }
      bas = i + 1;
    }
  }

  Serial.println("\n==================== [SD KART DOGRULAMA RAPORU] ====================");
  Serial.printf("Dosya: %s | Boyut: %lu bayt | Oturum Satiri: %lu\n",
                _dosyaAdi, (unsigned long)_boyut, _satirSayisi);
  int basIdx = max(0, toplam - adet);
  for (int i = basIdx; i < toplam; i++) {
    Serial.printf("  [%d] %s\n", i + 1, satirlar[i].c_str());
  }
  Serial.println("======================================================================");
}
