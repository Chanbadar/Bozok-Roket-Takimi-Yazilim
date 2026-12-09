#include <Arduino.h>
#include <Wire.h>
#include "../include/config.h"
#include "baro.h"
#include "imu.h"
#include "gps.h"
#include "sd_logger.h"

namespace {
BaroCihaz baro1;
BaroCihaz baro2;
Gy85Imu imu;
GpsModul gps;
SdLogger sdLogger;

unsigned long sonYazdirmaMs = 0;
unsigned long sonSdOzetMs = 0;

void i2cTara() {
  TwoWire* hatlar[] = {&Wire, &Wire1, &Wire2};
  const char* adlar[] = {"Wire", "Wire1", "Wire2"};

  for (int h = 0; h < 3; h++) {
    Serial.printf("  -> %s: ", adlar[h]);
    int adet = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
      hatlar[h]->beginTransmission(addr);
      if (hatlar[h]->endTransmission() == 0) {
        Serial.printf("[0x%02X] ", addr);
        adet++;
        baroHatKaydet(hatlar[h], adlar[h], addr, baro1, baro2);
      }
    }
    if (adet == 0) Serial.print("Cihaz yok");
    Serial.println();
  }
}

void seriKomutOku() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 's' || c == 'S') {
      sdLogger.sonSatirlariYazdir(5);
    }
  }
}
} // namespace

void setup() {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);

  Serial.begin(SERIAL_BAUD_RATE);
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0 < 2500)) {}

  Wire.begin();
  Wire1.begin();
  Wire2.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  Wire1.setClock(I2C_CLOCK_HZ);
  Wire2.setClock(I2C_CLOCK_HZ);

  gps.begin(GPS_PORT, GPS_BAUD_RATE);

  Serial.println("\n[ADIM 1] I2C Hatlari Taraniyor...");
  i2cTara();

  Serial.println("\n[ADIM 2] Barometreler Baslatiliyor...");
  if (baroBaslat(baro1)) {
    Serial.printf("  -> [BARO-1 OK] %s 0x%02X | Yer Basinci: %.2f hPa\n", baro1.hatAdi, baro1.addr, baro1.yerBasinci);
  } else {
    Serial.println("  -> [BARO-1 YOK/HATA]");
  }
  if (baroBaslat(baro2)) {
    Serial.printf("  -> [BARO-2 OK] %s 0x%02X | Yer Basinci: %.2f hPa\n", baro2.hatAdi, baro2.addr, baro2.yerBasinci);
  } else {
    Serial.println("  -> [BARO-2 YOK/HATA]");
  }

  Serial.println("\n[ADIM 3] GY-85 IMU Baslatiliyor (Wire2: 25/24)...");
  imu.begin(&Wire2);
  Serial.printf("  -> ADXL345: %s | ITG3205: %s | HMC5883L: %s\n",
                imu.adxlBulundu() ? "OK" : "YOK",
                imu.itgBulundu()  ? "OK" : "YOK",
                imu.hmcBulundu()  ? "OK" : "YOK");

  Serial.println("\n[ADIM 4] SD Kart Baslatiliyor...");
  if (sdLogger.begin()) {
    Serial.printf("  -> [SD KART OK] Dosya: %s\n", sdLogger.dosyaAdi());
  } else {
    Serial.println("  -> [SD KART UYARI] Baslatilamadi.");
  }

  digitalWrite(PIN_LED, LOW);
}

void loop() {
  seriKomutOku();
  gps.poll();

  if (millis() - sonYazdirmaMs >= TELEMETRY_MS) {
    sonYazdirmaMs = millis();
    digitalWrite(PIN_LED, !digitalRead(PIN_LED));

    BaroOkuma b1, b2;
    baroOku(baro1, b1);
    baroOku(baro2, b2);

    ImuVeri iv;
    imu.update(iv);

    const GpsVeri &gv = gps.veri();

    Serial.println("--------------------------------------------------------------------------------");
    unsigned long gecenMs = millis();
    unsigned long toplamSn = gecenMs / 1000;
    unsigned long saat = toplamSn / 3600;
    unsigned long dk   = (toplamSn % 3600) / 60;
    unsigned long sn   = toplamSn % 60;
   
    Serial.printf("[ZAMAN: %02lu:%02lu:%02lu (%lu ms)]\n", saat, dk, sn, gecenMs);
    if (b1.ok) Serial.printf("  Baro-1 (%s 0x%02X): %.2f hPa | %.2f C | Irtifa: %.2f m\n", baro1.hatAdi, baro1.addr, b1.basinc, b1.sicaklik, b1.irtifa);
    if (b2.ok) Serial.printf("  Baro-2 (%s 0x%02X): %.2f hPa | %.2f C | Irtifa: %.2f m\n", baro2.hatAdi, baro2.addr, b2.basinc, b2.sicaklik, b2.irtifa);
    if (iv.adxlOk) Serial.printf("  Ivme (g): X=%+5.2f Y=%+5.2f Z=%+5.2f\n", iv.ax, iv.ay, iv.az);
    if (iv.itgOk)  Serial.printf("  Jiro (d/s): X=%+6.1f Y=%+6.1f Z=%+6.1f\n", iv.gx, iv.gy, iv.gz);
    if (iv.hmcOk)  Serial.printf("  Manyetik: X=%+5.1f Y=%+5.1f Z=%+5.1f | Pusula: %.1f deg\n", iv.mx, iv.my, iv.mz, iv.heading);
    Serial.printf("  GPS Bayt: %lu | UTC: %s | Uydu: %d | Fix: %d\n", gv.gelenBayt, gv.utcZaman, gv.uyduSayisi, gv.fixDurumu);
    Serial.printf("  GPS Son Cumle: %s\n", gv.sonCumle);
     if (gv.fixDurumu > 0 && gv.konumGecerli) {
      char enlemYon  = (gv.enlem  >= 0.0f) ? 'N' : 'S';
      char boylamYon = (gv.boylam >= 0.0f) ? 'E' : 'W';
      float enlemAbs  = (gv.enlem  < 0.0f) ? -gv.enlem  : gv.enlem;
      float boylamAbs = (gv.boylam < 0.0f) ? -gv.boylam : gv.boylam;

      Serial.printf("  Konum: %.6f %c, %.6f %c | Irtifa: %.1f m\n",
                    enlemAbs, enlemYon, boylamAbs, boylamYon, gv.irtifa);
      Serial.printf("  Google Maps: https://maps.google.com/?q=%.6f,%.6f\n",
                    gv.enlem, gv.boylam);
    } else {
      Serial.println("  Konum: Bekleniyor (Fix yok)");
    }
    char csvSatir[320];

    snprintf(csvSatir, sizeof(csvSatir),
             "%lu,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%lu,%s,%d,%d,%.6f,%.6f,%.1f",
             millis(),
             b1.ok ? b1.basinc : NAN, b1.ok ? b1.sicaklik : NAN, b1.ok ? b1.irtifa : NAN,
             b2.ok ? b2.basinc : NAN, b2.ok ? b2.sicaklik : NAN, b2.ok ? b2.irtifa : NAN,
             iv.ax, iv.ay, iv.az, iv.gx, iv.gy, iv.gz, iv.mx, iv.my, iv.mz,
             gv.gelenBayt, gv.utcZaman, gv.uyduSayisi, gv.fixDurumu,
             gv.enlem, gv.boylam, gv.irtifa);

    sdLogger.satirYaz(csvSatir);

    if (sdLogger.hazir() && (millis() - sonSdOzetMs >= 5000)) {
      sonSdOzetMs = millis();
      Serial.printf("  [SD KART] %s | Satir: %lu | Boyut: %lu B\n",
                    sdLogger.dosyaAdi(), sdLogger.yazilanSatir(), (unsigned long)sdLogger.dosyaBoyutu());
    }
  }
}
