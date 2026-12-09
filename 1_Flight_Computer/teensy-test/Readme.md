# Uçuş Kontrol Bilgisayarı (UKB) — Teensy 4.1 Test ve Veri Toplama Yazılımı

**Bozok Roket Takımı** bünyesinde geliştirilen roket **Uçuş Kontrol Bilgisayarı (UKB)** için **Teensy 4.1** üzerinde çalışan modüler **PlatformIO** sensör test, telemetri ve veri kayıt yazılımıdır.

* **Proje Alt Klasörü:** [1_Flight_Computer/teensy-test](https://github.com/Chanbadar/Bozok-Roket-Takimi-Yazilim/tree/main/1_Flight_Computer/teensy-test)
* **Ana Depo:** [Chanbadar/Bozok-Roket-Takimi-Yazilim](https://github.com/Chanbadar/Bozok-Roket-Takimi-Yazilim)

---

## Sistem Özeti ve Özellikler

* **Harici Kütüphane Bağımlılığı Yok:** Tüm sensör sürücüleri (`MS5611`, `ADXL345`, `ITG3205`, `HMC5883L`, NMEA GPS ayrıştırıcı) gömülü ve bağımsız olarak yazılmıştır; yalnızca Teensy çekirdek `Wire` ve `SD` kütüphanelerini kullanır.
* **Çift Barometre Desteği (`Wire` & `Wire1`):** İki farklı I2C veri yolu üzerinden aynı `0x77` (veya `0x76`) adresli MS5611 barometrelerini çakışmasız okur, açılışta 10 örnekle yer basıncı kalibrasyonu yapar.
* **9 Eksen IMU (`Wire2`):** GY-85 modülü üzerinden 3 eksen ivme (`g`), 3 eksen açısal hız (`°/s`), 3 eksen manyetik alan ve pusula yön açısı (`°`) hesaplar.
* **GNSS / GPS (`Serial1`):** E108-GN04D modülünden `38400` bps hızında gelen NMEA (`GGA` / `RMC`) cümlelerini ayrıştırır; UTC saat, uydu sayısı, fix durumu, irtifa, `N/S - E/W` koordinat ve doğrudan **Google Maps** bağlantısı üretir.
* **Eşzamanlı Veri Kaydı:**
  * **Teensy Dahili SD Kart (`BUILTIN_SDCARD`):** Her açılışta otomatik artan `log_000.csv`, `log_001.csv` ... dosyalarına 23 sütunlu temiz CSV kaydı alır.
  * **Bilgisayar (`tools/serial_logger.py`):** Linux ve Windows'ta Teensy seri portunu otomatik bulup çıktıyı canlı ekrana basar ve `src/data/` altına zaman damgalı kayıt dosyası oluşturur.

---

## Nasıl Çalışır?

1. **Başlatma (`setup`):**
   * `Wire`, `Wire1` ve `Wire2` I2C hatları `100 kHz` hızında taranır ve algılanan cihaz adresleri seri porta raporlanır.
   * Barometreler sıfırlanır, kalibrasyon katsayıları okunur ve 10 ölçüm ortalamasıyla yer basıncı referansı (`yerBasinci`) belirlenir.
   * GY-85 IMU sensörleri başlatılır, `Serial1` (`38400` bps + 512 bayt ek RX tamponu) ile GPS dinlemeye alınır.
   * Teensy dahili SD kartında bir sonraki boş `log_XXX.csv` dosyası açılır ve CSV başlık satırı yazılır.
2. **Ana Döngü (`loop`):**
   * `gps.poll()` her döngüde kesintisiz çalışarak `Serial1` üzerinden gelen NMEA cümlelerini ayrıştırır.
   * Seri porttan `s` veya `S` karakteri gönderildiğinde aktif SD kart dosyasının boyutu, oturum satır sayısı ve son 5 satırı ekrana basılır.
   * Her **`1000 ms`**'de (`TELEMETRY_MS`) bir sensörler okunur; çalışma süresi (`SS:DD:SN`), barometre, IMU, GPS ve geçerli fix varsa `N/E` formatında Google Maps bağlantısı seri monitöre yazdırılır ve SD karta yeni bir CSV satırı eklenir.

---

## Proje Dosya Yapısı

```text
1_Flight_Computer/teensy-test/
├── include/
│   └── config.h              # Baud hızları, I2C hızı (100 kHz), periyot ve adres sabitleri
├── src/
│   ├── main.cpp              # I2C tarama, ana döngü, seri çıktı ve SD kayıt orkestrasyonu
│   ├── baro.h / baro.cpp     # Çift MS5611 sürücüsü, yer kalibrasyonu ve irtifa hesabı
│   ├── imu.h / imu.cpp       # GY-85 (ADXL345, ITG3205, HMC5883L) sürücüsü
│   ├── gps.h / gps.cpp       # E108-GN04D UART (512 B tampon) ve NMEA GGA/RMC ayrıştırıcı
│   ├── sd_logger.h / .cpp    # BUILTIN_SDCARD CSV kaydedici ve 's'/'S' doğrulama raporu
│   └── Readme.md             # Hızlı PlatformIO derleme/monitör notu
├── tools/
│   └── serial_logger.py      # Linux & Windows ortak seri port kayıt betiği
└── platformio.ini            # Teensy 4.1 PlatformIO yapılandırması
```

*(Bilgisayarda `tools/serial_logger.py` çalıştırıldığında kayıtlar için `src/data/` klasörü otomatik oluşturulur.)*

---

## Teensy 4.1 Pin ve Modül Bağlantıları

| Modül | Hat / Port | Teensy 4.1 Pinleri | Adres / Hız |
| :--- | :--- | :--- | :--- |
| **Barometre 1 (MS5611)** | `Wire` | **Pin 18 (SDA)**, **Pin 19 (SCL)** | `0x77` (veya `0x76`) @ `100 kHz` |
| **Barometre 2 (MS5611)** | `Wire1` | **Pin 17 (SDA1)**, **Pin 16 (SCL1)** | `0x77` (veya `0x76`) @ `100 kHz` |
| **GY-85 IMU** (`ADXL345`, `ITG3205`, `HMC5883L`) | `Wire2` | **Pin 25 (SDA2)**, **Pin 24 (SCL2)** | `0x53`, `0x68`, `0x1E` @ `100 kHz` |
| **GPS Modülü (E108-GN04D)** | `Serial1` | **Pin 0 (RX1)** ← GPS `TXD`<br>**Pin 1 (TX1)** → GPS `RXD` | `38400` bps (UART 3.3V) |
| **SD Kart & Durum LED'i** | Dahili | `BUILTIN_SDCARD` / **Pin 13** | — |

> **Önemli Not:** İki barometrenin de adresi `0x77` ise mutlaka biri `Wire` (Pin 18/19), diğeri `Wire1` (Pin 17/16) hattına bağlanmalıdır. İkisi aynı hatta bağlanırsa I2C adres çakışması oluşur.

---

## Gereksinimler

* **PlatformIO CLI (`pio`)** veya **VS Code PlatformIO IDE** eklentisi
* **Python 3.7+** (bilgisayara seri log almak için) ve **`pyserial`** paketi
* Teensy 4.1 USB veri kablosu

---

## Kurulum ve Kullanım

### 1. Depoyu İndirme

```bash
git clone https://github.com/Chanbadar/Bozok-Roket-Takimi-Yazilim.git
cd Bozok-Roket-Takimi-Yazilim/1_Flight_Computer/teensy-test
```

---

### 2. Linux Ortamında Kurulum ve Çalıştırma

1. Python `pyserial` paketini kurun:
   ```bash
   pip3 install pyserial
   ```
2. Kodu derleyin ve Teensy 4.1'e yükleyin *(önce açık seri monitör varsa kapatın)*:
   ```bash
   pio run -t upload
   ```
3. Yalnızca canlı çıktı izlemek için:
   ```bash
   pio device monitor
   ```
4. Çıktıyı hem ekranda izlemek hem bilgisayara kaydetmek için *(Teensy portunu otomatik bulur)*:
   ```bash
   python3 tools/serial_logger.py
   ```
   Portu elle belirtmek isterseniz:
   ```bash
   python3 tools/serial_logger.py --port /dev/ttyACM0
   ```
5. Kaydı durdurmak için **`Ctrl + C`** tuşlarına basın.

---

### 3. Windows Ortamında Kurulum ve Çalıştırma (PowerShell / CMD)

1. Proje dizinine geçin:
   ```powershell
   cd Bozok-Roket-Takimi-Yazilim\1_Flight_Computer\teensy-test
   ```
2. Python `pyserial` paketini kurun:
   ```powershell
   pip install pyserial
   ```
3. Açık `pio device monitor` veya seri portu meşgul eden başka bir program varsa kapatın, ardından kodu Teensy 4.1'e yükleyin:
   ```powershell
   pio run -t upload
   ```
4. Çıktıyı canlı izlemek için:
   ```powershell
   pio device monitor
   ```
   Bilgisayara kayıt almak için *(Teensy portunu otomatik algılar)*:
   ```powershell
   python tools\serial_logger.py
   ```
   Portu elle belirtmek isterseniz (`COM3` yerine Aygıt Yöneticisindeki portu yazın):
   ```powershell
   python tools\serial_logger.py --port COM3
   ```
5. Kaydı durdurmak için **`Ctrl + C`** tuşlarına basın.

---

## Çıktı Formatı ve Veri Kaydı

### Seri Monitör Örnek Çıktısı

```text
--------------------------------------------------------------------------------
[ZAMAN: 00:06:07 (367275 ms)]
  Baro-1 (Wire 0x77): 875.42 hPa | 21.30 C | Irtifa: 0.15 m
  Baro-2 (Wire1 0x77): 875.38 hPa | 21.25 C | Irtifa: 0.12 m
  Ivme (g): X=+0.00 Y=+0.02 Z=-0.94
  Jiro (d/s): X=  -1.2 Y=  -3.7 Z=  -1.3
  Manyetik: X=-175.0 Y=+1136.0 Z=+1272.0 | Pusula: 98.8 deg
  GPS Bayt: 206764 | UTC: 15:51:13 | Uydu: 4 | Fix: 1
  GPS Son Cumle: $GNGLL,3946.39045,N,03447.71882,E,155113.00,A,A*76
  Konum: 39.773174 N, 34.795314 E | Irtifa: 1280.4 m
  Google Maps: https://maps.google.com/?q=39.773174,34.795314
  [SD KART] log_092.csv | Satir: 365 | Boyut: 51353 B
```

### Teensy SD Kart CSV Sütunları (`log_XXX.csv`)

Seri monitöre `s` veya `S` yazıp Enter'a basarak aktif dosyanın son 5 satırını canlı doğrulayabilirsiniz (kayıt otomatik yapıldığı için `s` tuşuna basmanız zorunlu değildir).

```text
ZamanMs,P1_hPa,T1_C,H1_m,P2_hPa,T2_C,H2_m,Ax_g,Ay_g,Az_g,Gx_dps,Gy_dps,Gz_dps,Mx,My,Mz,GpsBayt,GpsUtc,GpsUydu,GpsFix,Lat,Lng,GpsAlt_m
```

### Bilgisayar Kayıtları (`src/data/`)

`tools/serial_logger.py` çalıştırıldığında çıktı metni `src/data/telemetri_YYYY-MM-DD_HH-MM-SS.csv` dosyasına yazılır. `.gitignore` içinde `*.csv` tanımlı olduğu için test kayıtları Git'e gönderilmez.

---

## Sorun Giderme

* **GPS Bayt artıyor ama `UTC: --:--:--`, `Uydu: 0`, `Fix: 0` kalıyor:**
  * `GPS Son Cumle` satırında `$GNGGA` / `$GNRMC` / `$GNGLL` gibi okunabilir ASCII cümleleri yerine bozuk semboller varsa [include/config.h](include/config.h) içindeki `GPS_BAUD_RATE` değerini modülünüze göre (`38400`, `9600` veya `115200`) değiştirin.
  * Okunabilir NMEA cümleleri gelmesine rağmen kilit yoksa: kapalı alanda sinyal alınamaması normaldir. Açık alanda anteni gökyüzüne dik tutup ilk açılış (Cold Start) için **1–3 dakika** sabit bekleyin. Sağlıklı konum kilidi için en az **4 uydu** gerekir.
* **Barometre görünmüyor veya hatalı basınç okuyor:**
  * Açılıştaki `[ADIM 1] I2C Hatlari Taraniyor...` çıktısında `Wire` ve `Wire1` üzerinde `0x77` (veya `0x76`) göründüğünü doğrulayın.
  * Kablolu/breadboard testlerinde sorun yaşamamak için `I2C_CLOCK_HZ` değeri `100000` Hz olarak tutulmalıdır.
* **`SerialException` / Port Meşgul Hatası:**
  * `pio run -t upload` veya `tools/serial_logger.py` çalıştırmadan önce açık olan `pio device monitor` oturumunu kapatın.
