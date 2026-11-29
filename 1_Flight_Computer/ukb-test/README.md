# UKB Tezgâh Test Yazılımı

**Oluşturulma tarihi:** 29 Kasım 2026

Teensy 4.1 üzerinde sensör iletişimini kontrol etmek için kullanılan PlatformIO
test projesidir. Bu yazılım **tezgâh testi içindir; uçuş yazılımı değildir**.

## Proje yapısı

```text
ukb-test/
├── .gitignore           # Derleme çıktıları ve yerel IDE dosyaları
├── platformio.ini       # Teensy 4.1 derleme ve seri port ayarları
├── README.md            # Projenin kapsamı ve kullanım başlangıcı
├── TEST_PROSEDURU.md    # Güvenli test adımları ve sonuç kontrol listesi
└── src/
    └── main.cpp         # Sensör başlatma, okuma ve seri çıktı
```

### Kaynak kodda gezinme

Sensör sürücüleri ve test akışı tek dosyada tutulur; bu küçük test projesi
herhangi bir harici sensör kütüphanesine bağlı değildir.

- `i2cWrite8`, `i2cRead`, `signedBE`, `signedLE`: ortak I2C erişimi ve ham
  sensör verilerinin işaretli sayılara dönüştürülmesi.
- `MS56xx`: barometre PROM/CRC kontrolü, ADC okuması ve iki olası model için
  sıcaklık/basınç hesapları.
- `startADXL` / `readADXL`, `startITG` / `readITG`,
  `startHMC` / `readHMC`: IMU bileşenlerini başlatma ve veri okuma.
- `setup`: seri portu, I2C hatlarını ve sensörleri başlatır.
- `loop`: sensörleri periyodik okur ve sonuçları seri porta yazar.

`platformio.ini` hedef kartı, Arduino yazılım çatısını, seri hızını ve derleyici
uyarılarını belirler. `.gitignore`, derleme çıktılarıyla makineye özel IDE
dosyalarının depoya eklenmesini önler.

## Test kapsamı

| Sensör | Beklenen adres | I2C hattı | Yazılımın yaptığı |
|---|---:|---|---|
| MS5611 veya MS5607 barometre #1 | `0x77` | `Wire` (SDA 18, SCL 19) | PROM/CRC kontrolü, sıcaklık ve basınç okuması |
| MS5611 veya MS5607 barometre #2 | `0x77` | `Wire1` (SDA 17, SCL 16) | PROM/CRC kontrolü, sıcaklık ve basınç okuması |
| ADXL345 ivmeölçer | `0x53` | `Wire` (SDA 18, SCL 19) | İvme değerleri |
| ITG3205 jiroskop | `0x68` | `Wire` (SDA 18, SCL 19) | Açısal hız ve yaklaşık sıcaklık |
| HMC5883L manyetometre | `0x1E` | `Wire` (SDA 18, SCL 19) | Kalibre edilmemiş manyetik alan değerleri |

ADXL345, ITG3205 ve HMC5883L, GY-85 olarak satılan bazı kartlarda bulunan
bileşenlerdir. Kartın üzerindeki gerçek sensörler ve modül revizyonu bu
varsayımlarla eşleşmeyebilir. Barometre modeli de doğrulanmadığı için yazılım
hem MS5611 hem MS5607 basınç hesabını raporlar; doğru model belirlenmeden bu
değerler ölçüm doğruluğu onayı sayılmaz.

**GPS, HW-291 ve uçuş kontrolü bu projede test edilmez.** Sensör kimliği,
kalibrasyon, irtifa hesabı ve uçuş emniyeti de doğrulanmamıştır.

## Gereksinimler

- Teensy 4.1
- PlatformIO Core (`pio`) veya VS Code PlatformIO eklentisi
- Sensör kartlarının kendi veri sayfalarına uygun, enerjisizken kontrol edilmiş
  bağlantıları

Harici PlatformIO kütüphanesi gerekmez; proje Arduino yazılım çatısının `Wire`
arayüzünü kullanır.

## Derleme ve çalıştırma

Komutları depo kök dizininden çalıştırın:

```sh
cd 1_Flight_Computer/ukb-test
pio run
pio run -t upload
pio device monitor -b 115200
```

Seri port otomatik seçilmezse son komuta portu ekleyin:

```sh
pio device monitor -b 115200 --port <seri-port>
```

Örnek port adları işletim sistemine göre değişir (`/dev/cu.usbmodem...`,
`/dev/ttyACM...` veya `COM...`). Seri çıktı hızı `115200` baud'dur ve sensör
verileri yaklaşık her 500 ms'de bir raporlanır.

## Seri çıktıyı yorumlama

- `HAZIR`: Başlatma ve varsa barometre PROM CRC kontrolü başarılı.
- `HATA`: Sensör başlatılamadı; besleme, kablolama, adres ve sensör modelini
  kontrol edin.
- `OKUMA_HATASI`: Başlatılmış sensörden o örnekte geçerli veri okunamadı.
- `FARK`: İki barometrenin sıcaklık ve basınç hesapları arasındaki fark.
- `İVME BÜYÜKLÜĞÜ`: İvme vektörünün büyüklüğü; kart hareketsizken yaklaşık `1 g`
  olması beklenir.

## Güvenlik ve sınırlar

- Sensörleri bağlamadan veya çıkarmadan önce sistemi enerjisiz bırakın.
- 5 V uygulamayın. Teensy ve her sensör kartının gerilim toleransını, pin
  sırasını ve lojik seviyelerini kendi veri sayfasından doğrulayın.
- GY-85 kartlarının pin adları ve güç devreleri revizyona göre değişebilir;
  doğrulanmamış bir pin bağlantısını bu dokümandan çıkarsamayın.
- I2C hatlarını enerjilendirmeden önce kısa devre, ortak GND, adres ve pull-up
  durumlarını kontrol edin.
- Bu test çıktısını uçuşa hazır sensör verisi veya uçuş kontrol girdisi olarak
  kullanmayın.

Adım adım kontrol listesi ve test kayıt tablosu için
[TEST_PROSEDURU.md](./TEST_PROSEDURU.md) dosyasına bakın.
