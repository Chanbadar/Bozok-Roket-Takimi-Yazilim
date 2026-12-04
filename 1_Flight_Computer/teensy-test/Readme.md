# Uçuş Kontrol Bilgisayarı (UKB) — Teensy 4.1 Yazılımı

Bu proje, roket **Uçuş Kontrol Bilgisayarı (UKB)** için **Teensy 4.1** üzerinde çalışan modüler **PlatformIO** yazılımını, donanım bağlantı haritasını ve hem **Linux** hem **Windows** ortamlarında telemetri kaydı alma adımlarını içerir. Sistem çift MS5611 barometre, GY-85 IMU (`ADXL345`, `ITG3205`, `HMC5883L`) ve E108-GN04D GPS modülünden veri toplar; bu verileri eşzamanlı olarak Teensy 4.1'in dahili SD kartına (`BUILTIN_SDCARD`) ve bilgisayardaki `src/data/` klasörüne CSV/log dosyaları olarak kaydeder.

## Dosyalar ve Ne İşe Yaradıkları

* **`include/config.h`:** Baud hızları, I2C saat hızı (`400000` Hz), telemetri periyodu, LED pini ve sensör I2C adresleri gibi ortak sabitleri tutar.
* **`src/main.cpp`:** I2C hatlarını tarar, sensörleri ve SD kartı başlatır, ana döngüde sensör/GPS verilerini toplar, seri komutları (`s` / `S`) dinler ve telemetri çıktısı üretir.
* **`src/baro.h` ve `src/baro.cpp`:** Çift MS5611 barometreyi başlatır, başlangıçta yer basıncı kalibrasyonu yapar ve basınç, sıcaklık ile irtifa değerlerini okur.
* **`src/imu.h` ve `src/imu.cpp`:** `Wire2` hattındaki GY-85 sensörlerinden (`ADXL345` ivme, `ITG3205` jiroskop, `HMC5883L` manyetometre ve pusula) veri okur.
* **`src/gps.h` ve `src/gps.cpp`:** `Serial1` üzerinden `115200` bps hızında gelen NMEA (`GGA`/`RMC`) cümlelerini ayrıştırarak UTC saat, uydu sayısı, fix durumu ve konum bilgisini günceller.
* **`src/sd_logger.h` ve `src/sd_logger.cpp`:** Teensy dahili SD kartında `log_000.csv`, `log_001.csv` şeklinde artan dosyalar açar, satırları kaydeder ve `s` / `S` komutuyla son satırları raporlar.
* **`src/data/`:** Bilgisayara alınan seri telemetri kayıtlarının tutulduğu klasördür.
* **`tools/serial_logger.py`:** Linux ve Windows'ta seri portu okuyup çıktıyı hem ekrana basan hem de `src/data/` altına tarih-saatli dosya olarak kaydeden ortak Python betiğidir.
* **`requirements.txt`:** Bilgisayar tarafındaki seri kayıt betiği için gereken Python paketlerini (`pyserial`) listeler.
* **`platformio.ini`:** Teensy 4.1 hedef kartı ve PlatformIO derleme/yükleme ayarlarını tanımlar.

## Teensy 4.1 Pin ve Modül Bağlantıları

* **Barometre 1 (MS5611):** `Wire` hattı — **Pin 18 (SDA)**, **Pin 19 (SCL)**, I2C adresi `0x77`
* **Barometre 2 (MS5611):** `Wire1` hattı — **Pin 17 (SDA1)**, **Pin 16 (SCL1)**, I2C adresi `0x77`
* **GY-85 IMU (`ADXL345`, `ITG3205`, `HMC5883L`):** `Wire2` hattı — **Pin 25 (SDA2)**, **Pin 24 (SCL2)** (adresler: `0x53`, `0x68`, `0x1E`)
* **GPS Modülü (E108-GN04D):** `Serial1` portu — **Pin 0 (RX1)** (GPS TXD), **Pin 1 (TX1)** (GPS RXD), `115200` bps
* **Dahili SD Kart ve LED:** Teensy 4.1 dahili SD yuvası (`BUILTIN_SDCARD`) ve dahili LED (**Pin 13**)

## Linux Kurulum ve Kullanım

1. Depoyu klonlayın ve `teensy-test` dizinine geçin:
   ```bash
   git clone <repo-url>
   cd <repo-klasoru>/1_Flight_Computer/teensy-test
   ```
2. Python bağımlılığını kurun:
   ```bash
   pip install -r requirements.txt
   ```
   *(Sisteminizde `pip3` kullanılıyorsa `pip3 install -r requirements.txt` yazın.)*
3. Kayıt öncesi açık `pio device monitor` varsa kapatın ve kodu Teensy 4.1'e yükleyin:
   ```bash
   pio run -t upload
   ```
4. Kayıtları oluşturmak için terminale şu komutu yapıştırıp çalıştırın:
   ```bash
   python3 tools/serial_logger.py --port /dev/ttyACM0
   ```
   *(Port adını otomatik bulmak isterseniz `python3 tools/serial_logger.py` komutunu da kullanabilirsiniz.)*
5. Kaydı bitirmek için **`Ctrl + C`** tuşlarına basın.

## Windows Kurulum ve Kullanım

1. PowerShell veya CMD açın, depoyu klonlayın ve `teensy-test` dizinine geçin:
   ```powershell
   git clone <repo-url>
   cd <repo-klasoru>\1_Flight_Computer\teensy-test
   ```
2. Python bağımlılığını kurun:
   ```powershell
   pip install -r requirements.txt
   ```
3. Kayıt öncesi açık `pio device monitor` veya seri portu meşgul eden başka bir pencereyi kapatın, ardından kodu Teensy 4.1'e yükleyin:
   ```powershell
   pio run -t upload
   ```
4. Kayıtları oluşturmak için terminale şu komutu yapıştırıp çalıştırın (`COM3` yerine Aygıt Yöneticisindeki portu yazın):
   ```powershell
   python tools\serial_logger.py --port COM3
   ```
   *(Port adını otomatik bulmak isterseniz `python tools\serial_logger.py` komutunu da kullanabilirsiniz.)*
5. Kaydı bitirmek için **`Ctrl + C`** tuşlarına basın.

## Logların Kaydedildiği Yerler ve Test Notları

* **Teensy Dahili SD Kartı (`BUILTIN_SDCARD`):** `log_000.csv`, `log_001.csv` ... dosyalarına temiz CSV telemetri satırları yazılır. Çalışma sırasında seri porta `s` veya `S` gönderildiğinde aktif SD dosyasının boyutu, oturum satır sayısı ve son 5 satırı ekrana basılır.
* **Bilgisayar (`src/data/`):** `tools/serial_logger.py` çalıştırıldığında `src/data/telemetri_YYYY-MM-DD_HH-MM-SS.csv` dosyası oluşturulur ve seri porttan gelen veriler eşzamanlı olarak bu dosyaya kaydedilir.
* **Kapalı Alan GPS Durumu:** Kapalı alanda uydu sinyali alınamadığında `Fix: 0` ve `UTC: --:--:--` görünmesi normaldir; uydu kilidi için açık alan veya pencere kenarı testi yapılmalıdır.