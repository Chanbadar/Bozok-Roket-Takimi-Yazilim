#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <stdint.h>

// TEKNOFEST UKB tezgâh tanılama yazılımı; uçuş yazılımı DEĞİLDİR.
// I2C0: SDA=18, SCL=19, GY-85 + barometre #1 @0x77
// I2C1: SDA=17, SCL=16, barometre #2 @0x77
// Güç varken sensör bağlantılarını değiştirmeyin.

constexpr uint8_t BARO_ADDR = 0x77;
constexpr uint32_t I2C_HZ = 100000;
constexpr uint32_t REPORT_MS = 500;
constexpr float NAN_F = NAN;

// Aşağıdaki sensör sürücülerinin ortak kullandığı temel yardımcılar.
bool i2cWrite8(TwoWire &bus, uint8_t addr, uint8_t reg, uint8_t value) {
  bus.beginTransmission(addr);
  bus.write(reg);
  bus.write(value);
  return bus.endTransmission() == 0;
}

bool i2cRead(TwoWire &bus, uint8_t addr, uint8_t reg, uint8_t *out,
             size_t len) {
  bus.beginTransmission(addr);
  bus.write(reg);
  if (bus.endTransmission(false) != 0)
    return false;
  if (bus.requestFrom(addr, (uint8_t)len) != len)
    return false;
  for (size_t i = 0; i < len; ++i)
    out[i] = (uint8_t)bus.read();
  return true;
}

int16_t signedBE(const uint8_t *p) {
  return (int16_t)((uint16_t(p[0]) << 8) | p[1]);
}
int16_t signedLE(const uint8_t *p) {
  return (int16_t)((uint16_t(p[1]) << 8) | p[0]);
}

// MS5611/MS5607 uyumlu barometre sürücüsü. Fiziksel barometre modeli henüz
// doğrulanmadığı için her iki telafi modeli de raporlanır.
class MS56xx {
public:
  explicit MS56xx(TwoWire &i2c) : bus(i2c) {}
  struct Data {
    bool ok = false;
    float tempC = NAN;
    float ms5611_hPa = NAN;
    float ms5607_hPa = NAN;
  };

  bool begin() {
    ready = false;
    if (!send(0x1E))
      return false; // Sıfırlama komutu gönderilemedi.
    delay(5);
    for (uint8_t i = 0; i < 8; ++i) {
      if (!readWord((uint8_t)(0xA0 + 2 * i), prom[i]))
        return false;
    }
    for (uint8_t i = 1; i <= 6; ++i) {
      if (prom[i] == 0 || prom[i] == 0xFFFF)
        return false;
    }
    if (!crcOK())
      return false;
    ready = true;
    return true;
  }

  bool isReady() const { return ready; }

  Data read() {
    Data data;
    if (!ready)
      return data;
    uint32_t D1 = 0, D2 = 0;
    if (!adc(0x48, D1) || !adc(0x58, D2))
      return data; // OSR4096 ölçüm dönüşümü başarısız.
    const int64_t dt = int64_t(D2) - int64_t(prom[5]) * 256LL;
    const int64_t t = 2000LL + (dt * int64_t(prom[6])) / 8388608LL;

    // MS5611 telafisi: OFF C2*2^16 + C4*dT/2^7, SENS C1*2^15 + C3*dT/2^8.
    const int64_t off5611 =
        int64_t(prom[2]) * 65536LL + int64_t(prom[4]) * dt / 128LL;
    const int64_t sens5611 =
        int64_t(prom[1]) * 32768LL + int64_t(prom[3]) * dt / 256LL;
    // MS5607 telafisi: OFF C2*2^17 + C4*dT/2^6, SENS C1*2^16 + C3*dT/2^7.
    const int64_t off5607 =
        int64_t(prom[2]) * 131072LL + int64_t(prom[4]) * dt / 64LL;
    const int64_t sens5607 =
        int64_t(prom[1]) * 65536LL + int64_t(prom[3]) * dt / 128LL;

    const int64_t p5611 =
        ((int64_t(D1) * sens5611 / 2097152LL) - off5611) / 32768LL;
    const int64_t p5607 =
        ((int64_t(D1) * sens5607 / 2097152LL) - off5607) / 32768LL;

    data.tempC = static_cast<float>(t) / 100.0f;
    data.ms5611_hPa = static_cast<float>(p5611) / 100.0f;
    data.ms5607_hPa = static_cast<float>(p5607) / 100.0f;

    data.ok = isfinite(data.tempC) && data.tempC > -40 && data.tempC < 85 &&
              data.ms5611_hPa > 10 && data.ms5611_hPa < 1200 &&
              data.ms5607_hPa > 10 && data.ms5607_hPa < 1200;
    return data;
  }

private:
  TwoWire &bus;
  uint16_t prom[8] = {};
  bool ready = false;

  bool send(uint8_t cmd) {
    bus.beginTransmission(BARO_ADDR);
    bus.write(cmd);
    return bus.endTransmission() == 0;
  }
  bool readWord(uint8_t cmd, uint16_t &out) {
    if (!send(cmd))
      return false;
    if (bus.requestFrom(BARO_ADDR, (uint8_t)2) != 2)
      return false;
    out = (uint16_t(bus.read()) << 8) | (uint8_t)bus.read();
    return true;
  }
  bool adc(uint8_t cmd, uint32_t &value) {
    if (!send(cmd))
      return false;
    delay(10);
    if (!send(0x00))
      return false;
    if (bus.requestFrom(BARO_ADDR, (uint8_t)3) != 3)
      return false;
    value = uint32_t(bus.read()) << 16;
    value |= uint32_t(bus.read()) << 8;
    value |= (uint8_t)bus.read();
    return value != 0 && value != 0xFFFFFFu;
  }
  bool crcOK() const {
    uint16_t n[8];
    for (int i = 0; i < 8; ++i)
      n[i] = prom[i];
    uint8_t stored = n[7] & 0x0F;
    n[7] &= 0xFF00;
    uint16_t rem = 0;
    for (int cnt = 0; cnt < 16; ++cnt) {
      if (cnt & 1)
        rem ^= (n[cnt >> 1] & 0x00FF);
      else
        rem ^= (n[cnt >> 1] >> 8);
      for (int bit = 0; bit < 8; ++bit) {
        rem =
            (rem & 0x8000) ? uint16_t((rem << 1) ^ 0x3000) : uint16_t(rem << 1);
      }
    }
    return stored == ((rem >> 12) & 0x0F);
  }
};

// IMU sensörlerinden okunan ortak eksen ve jiroskop veri yapıları.
struct Axes {
  bool ok = false;
  float x = NAN;
  float y = NAN;
  float z = NAN;
};
struct GyroData {
  Axes rate;
  float temperatureC = NAN;
};

// ADXL345 ivmeölçer: aygıt kimliğini doğrula, yapılandır ve XYZ değerlerini g cinsinden oku.
bool startADXL() {
  uint8_t id;
  return i2cRead(Wire, 0x53, 0x00, &id, 1) && id == 0xE5 &&
         i2cWrite8(Wire, 0x53, 0x2D, 0x00) &&
         i2cWrite8(Wire, 0x53, 0x31, 0x0B) && // Tam çözünürlük, ±16 g.
         i2cWrite8(Wire, 0x53, 0x2C, 0x0A) && // 100 Hz örnekleme.
         i2cWrite8(Wire, 0x53, 0x2D, 0x08);   // Ölçüm kipini başlat.
}
Axes readADXL() {
  Axes a;
  uint8_t b[6];
  if (!i2cRead(Wire, 0x53, 0x32, b, 6))
    return a;
  constexpr float k = 0.00390625f; // FULL_RES kipinde her LSB için g karşılığı.
  a.x = signedLE(&b[0]) * k;
  a.y = signedLE(&b[2]) * k;
  a.z = signedLE(&b[4]) * k;
  a.ok = true;
  return a;
}

// ITG3205 jiroskop: WHO_AM_I kimliğini doğrula, yapılandır ve XYZ değerlerini derece/saniye oku.
bool startITG() {
  uint8_t who = 0;
  if (!i2cRead(Wire, 0x68, 0x00, &who, 1))
    return false;
  // WHO_AM_I yazmacının üst 6 biti yapılandırılabilir I2C adresini kodlar.
  if ((who & 0x7E) != 0x68)
    return false;
  return i2cWrite8(Wire, 0x68, 0x3E,
                   0x00) &&                 // Güç yönetimi, dahili saat.
         i2cWrite8(Wire, 0x68, 0x16, 0x1B); // ±2000 derece/saniye, 42 Hz alçak geçiren süzgeç.
}
GyroData readITG() {
  GyroData g;
  uint8_t b[8];
  if (!i2cRead(Wire, 0x68, 0x1B, b, 8))
    return g;
  const int16_t rawT = signedBE(&b[0]);
  g.temperatureC = 35.0f + (float(rawT) + 13200.0f) / 280.0f;
  g.rate.x = signedBE(&b[2]) / 14.375f;
  g.rate.y = signedBE(&b[4]) / 14.375f;
  g.rate.z = signedBE(&b[6]) / 14.375f;
  g.rate.ok = true;
  return g;
}

// HMC5883L manyetometre: kimliğini doğrula, yapılandır ve XYZ değerlerini µT cinsinden oku.
bool startHMC() {
  uint8_t id[3];
  if (!i2cRead(Wire, 0x1E, 0x0A, id, 3))
    return false;
  if (id[0] != 'H' || id[1] != '4' || id[2] != '3')
    return false;
  return i2cWrite8(Wire, 0x1E, 0x00, 0x70) && // 8 örnek ortalaması, 15 Hz.
         i2cWrite8(Wire, 0x1E, 0x01, 0x20) && // ±1,3 gauss ölçüm aralığı.
         i2cWrite8(Wire, 0x1E, 0x02, 0x00);   // Sürekli ölçüm kipi.
}
Axes readHMC() {
  Axes a;
  uint8_t status;
  if (!i2cRead(Wire, 0x1E, 0x09, &status, 1) || !(status & 0x01))
    return a;
  uint8_t b[6];
  if (!i2cRead(Wire, 0x1E, 0x03, b, 6))
    return a;
  // Veri sayfasındaki sıra X-Z-Y'dir; gauss başına 1090 LSB, mikroteslaya çevrilir.
  const int16_t x = signedBE(&b[0]), z = signedBE(&b[2]), y = signedBE(&b[4]);
  if (x == -4096 || y == -4096 || z == -4096)
    return a; // Taşma göstergesi.
  constexpr float k = 100.0f / 1090.0f;
  a.x = x * k;
  a.y = y * k;
  a.z = z * k;
  a.ok = true;
  return a;
}

MS56xx baro1(Wire), baro2(Wire1);
bool adxlReady = false, itgReady = false, hmcReady = false;
unsigned long lastReport = 0, reportNumber = 0;

// Seri çıktı biçimlendirmesini tek yerde tut; sürücüler doğrudan yazdırmak
// yerine veriyi veya geçersiz durum bilgisini döndürsün.
void printAxes(const char *label, const Axes &a, const char *unit) {
  Serial.print(label);
  if (!a.ok) {
    Serial.println(" OKUMA_HATASI");
    return;
  }
  Serial.printf(" X=%.3f Y=%.3f Z=%.3f %s\n", a.x, a.y, a.z, unit);
}
void printBaro(const char *label, const MS56xx::Data &d) {
  Serial.print(label);
  if (!d.ok) {
    Serial.println(" OKUMA_HATASI");
    return;
  }
  Serial.printf(" T=%.2f C | MS5611=%.2f hPa | MS5607=%.2f hPa\n", d.tempC,
                d.ms5611_hPa, d.ms5607_hPa);
}

void setup() {
  // Seri bağlantıyı ve iki I2C hattını başlat, ardından beklenen sensörleri hazırla.
  Serial.begin(115200);
  delay(1500);
  Wire.begin();
  Wire.setClock(I2C_HZ);
  Wire1.begin();
  Wire1.setClock(I2C_HZ);
  Serial.println("TEKNOFEST UKB | 5 SENSÖR TANILAMA (TEZGÂH TESTİ)");
  Serial.println("UYARI: MS5611/MS5607 fiziksel modeli henüz kesinleşmedi.");
  Serial.println(
      "Barometre irtifası / uçuş kontrolü için bu kodu KULLANMAYIN.");
  Serial.printf("BARO1 I2C0: %s (PROM CRC kontrol edildi)\n",
                baro1.begin() ? "HAZIR" : "HATA");
  Serial.printf("BARO2 I2C1: %s (PROM CRC kontrol edildi)\n",
                baro2.begin() ? "HAZIR" : "HATA");
  adxlReady = startADXL();
  itgReady = startITG();
  hmcReady = startHMC();
  delay(100);
  Serial.printf("ADXL345: %s\n", adxlReady ? "HAZIR" : "HATA");
  Serial.printf("ITG3205: %s\n", itgReady ? "HAZIR" : "HATA");
  Serial.printf("HMC5883L: %s\n", hmcReady ? "HAZIR" : "HATA");
}

void loop() {
  // Kullanılabilir sensörleri ayarlanan raporlama aralığında oku ve yazdır.
  if (millis() - lastReport < REPORT_MS)
    return;
  lastReport = millis();
  ++reportNumber;

  const auto p1 = baro1.read();
  const auto p2 = baro2.read();
  const Axes accel = adxlReady ? readADXL() : Axes{};
  const GyroData gyro = itgReady ? readITG() : GyroData{};
  const Axes mag = hmcReady ? readHMC() : Axes{};

  Serial.printf("\n--- ÖRNEK %lu | t=%lu ms ---\n", reportNumber, millis());
  printBaro("BARO1:", p1);
  printBaro("BARO2:", p2);
  if (p1.ok && p2.ok) {
    Serial.printf("FARK: dT=%.2f C dP5611=%.2f hPa dP5607=%.2f hPa\n",
                  fabsf(p1.tempC - p2.tempC),
                  fabsf(p1.ms5611_hPa - p2.ms5611_hPa),
                  fabsf(p1.ms5607_hPa - p2.ms5607_hPa));
  }
  printAxes("IVME:", accel, "g");
  if (accel.ok) {
    float magnitude =
        sqrtf(accel.x * accel.x + accel.y * accel.y + accel.z * accel.z);
    Serial.printf("İVME BÜYÜKLÜĞÜ=%.3f g (hareketsizken yaklaşık 1 g)\n",
                  magnitude);
  }
  printAxes("JIRO:", gyro.rate, "deg/s");
  if (gyro.rate.ok)
    Serial.printf("JİROSKOP SICAKLIĞI=%.2f C (yaklaşık)\n", gyro.temperatureC);
  printAxes("MANYETİK:", mag, "µT (kalibre edilmedi)");
  Serial.println("UYARI: Bunlar tezgâh testidir; sensör kimliği, kalibrasyon "
                 "ve uçuş emniyeti onaylanmadı.");
}
