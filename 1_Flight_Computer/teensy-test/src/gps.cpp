// src/gps.cpp
#include "gps.h"
#include <stdlib.h>
#include <string.h>

static uint8_t gpsRxTampon[512];

void GpsModul::begin(HardwareSerialIMXRT &port, uint32_t baud) {
  _port = &port;
  _port->addMemoryForRead(gpsRxTampon, sizeof(gpsRxTampon));
  _port->begin(baud);
}

void GpsModul::poll() {
  while (_port && _port->available() > 0) {
    karakterIsle((char)_port->read());
  }
}

float GpsModul::koordinatDonustur(const char* hamStr, char yon) {
  if (!hamStr || strlen(hamStr) < 4) return 0.0f;
  float ham = atof(hamStr);
  int derece = static_cast<int>(ham / 100.0f);
  float dakika = ham - (derece * 100.0f);
  float sonuc = derece + (dakika / 60.0f);
  if (yon == 'S' || yon == 'W') sonuc = -sonuc;
  return sonuc;
}

void GpsModul::karakterIsle(char c) {
  _veri.gelenBayt++;
  if (c == '\n' || c == '\r') {
    if (_idx > 5) {
      _buf[_idx] = '\0';
      strncpy(_veri.sonCumle, _buf, sizeof(_veri.sonCumle) - 1);
      _veri.sonCumle[sizeof(_veri.sonCumle) - 1] = '\0';
      cumleParse(_buf);
    }
    _idx = 0;
  } else if (_idx < static_cast<int>(sizeof(_buf) - 1)) {
    _buf[_idx++] = c;
  }
}

void GpsModul::cumleParse(char* cumle) {
  if (strstr(cumle, "GGA") != nullptr) {
    int alan = 0;
    char enlemStr[20] = "", boylamStr[20] = "";
    char enlemYon = 'N', boylamYon = 'E';
    char* p = cumle;

    while (p != nullptr) {
      char* sonraki = strchr(p, ',');
      if (sonraki) *sonraki = '\0';
      alan++;

      if (alan == 2 && strlen(p) >= 6) {
        snprintf(_veri.utcZaman, sizeof(_veri.utcZaman), "%.2s:%.2s:%.2s", p, p + 2, p + 4);
      } else if (alan == 3 && strlen(p) > 3) {
        strncpy(enlemStr, p, sizeof(enlemStr) - 1);
      } else if (alan == 4 && p[0] != '\0') {
        enlemYon = p[0];
      } else if (alan == 5 && strlen(p) > 3) {
        strncpy(boylamStr, p, sizeof(boylamStr) - 1);
      } else if (alan == 6 && p[0] != '\0') {
        boylamYon = p[0];
      } else if (alan == 7) {
        _veri.fixDurumu = atoi(p);
      } else if (alan == 8) {
        _veri.uyduSayisi = atoi(p);
      } else if (alan == 10 && p[0] != '\0') {
        _veri.irtifa = atof(p);
      }

      p = sonraki ? (sonraki + 1) : nullptr;
    }

    if (_veri.fixDurumu > 0 && strlen(enlemStr) > 3 && strlen(boylamStr) > 3) {
      _veri.enlem = koordinatDonustur(enlemStr, enlemYon);
      _veri.boylam = koordinatDonustur(boylamStr, boylamYon);
      _veri.konumGecerli = true;
    } else if (_veri.fixDurumu == 0) {
      _veri.konumGecerli = false;
    }
  } else if (strstr(cumle, "RMC") != nullptr) {
    int alan = 0;
    char durum = 'V';
    char enlemStr[20] = "", boylamStr[20] = "";
    char enlemYon = 'N', boylamYon = 'E';
    char* p = cumle;

    while (p != nullptr) {
      char* sonraki = strchr(p, ',');
      if (sonraki) *sonraki = '\0';
      alan++;

      if (alan == 2 && strlen(p) >= 6) {
        snprintf(_veri.utcZaman, sizeof(_veri.utcZaman), "%.2s:%.2s:%.2s", p, p + 2, p + 4);
      } else if (alan == 3 && p[0] != '\0') {
        durum = p[0];
      } else if (alan == 4 && strlen(p) > 3) {
        strncpy(enlemStr, p, sizeof(enlemStr) - 1);
      } else if (alan == 5 && p[0] != '\0') {
        enlemYon = p[0];
      } else if (alan == 6 && strlen(p) > 3) {
        strncpy(boylamStr, p, sizeof(boylamStr) - 1);
      } else if (alan == 7 && p[0] != '\0') {
        boylamYon = p[0];
      }

      p = sonraki ? (sonraki + 1) : nullptr;
    }

    if (durum == 'A' && strlen(enlemStr) > 3 && strlen(boylamStr) > 3) {
      _veri.enlem = koordinatDonustur(enlemStr, enlemYon);
      _veri.boylam = koordinatDonustur(boylamStr, boylamYon);
      _veri.konumGecerli = true;
      if (_veri.fixDurumu == 0) _veri.fixDurumu = 1;
    }
  }
}
