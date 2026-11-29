# UKB Tezgâh Test Prosedürü

**Proje oluşturulma tarihi:** 29 Kasım 2026

Bu prosedür, [README.md](./README.md) dosyasında listelenen sensörlerin Teensy
4.1 ile tezgâh üzerinde haberleşmesini kontrol eder. Test uçuş öncesi
sertifikasyon veya uçuşa hazır olma doğrulaması değildir.

## 1. Test öncesi güvenlik kontrolü

Güç vermeden önce her maddeyi doğrulayın:

| Kontrol | Beklenen durum | Sonuç |
|---|---|---|
| Sensör ve kart veri sayfaları | Parça modeli, pin sırası ve gerilim toleransı doğrulandı | ☐ |
| Teensy ve sensör beslemesi | Tüm kartlar için uyumlu lojik/besleme seviyesi belirlendi | ☐ |
| GY-85 revizyonu | Kart üzerindeki gerçek sensörler ve güç pinleri doğrulandı | ☐ |
| Kablolama | SDA/SCL, besleme ve ortak GND enerjisizken kontrol edildi | ☐ |
| I2C adresleri | Aynı hatta çakışma olmadığı doğrulandı | ☐ |
| Kısa devre kontrolü | Besleme hatlarında kısa devre yok | ☐ |

**Pin veya gerilim bilgisi doğrulanmadıysa güç vermeyin.** Bu prosedür,
sensörlerin güç pinleri için evrensel bir bağlantı şeması sağlamaz. Teensy'ye
veya sensörlere 5 V uygulamayın; üretici belgelerindeki elektriksel sınırları
esas alın.

## 2. Beklenen bağlantı ve sensörler

| Sensör | Teensy I2C hattı | Beklenen adres |
|---|---|---:|
| Barometre #1 | `Wire`: SDA 18, SCL 19 | `0x77` |
| Barometre #2 | `Wire1`: SDA 17, SCL 16 | `0x77` |
| ADXL345 | `Wire`: SDA 18, SCL 19 | `0x53` |
| ITG3205 | `Wire`: SDA 18, SCL 19 | `0x68` |
| HMC5883L | `Wire`: SDA 18, SCL 19 | `0x1E` |

Bu tablo yazılımın kullandığı hat ve adresleri gösterir; güç pinlerinin
bağlantısını tanımlamaz. İki barometrenin aynı `0x77` adresinde olması, ayrı
I2C hatlarında çalıştıkları için beklenen durumdur.

## 3. Yazılımı derleme ve yükleme

Depo kök dizininde:

```sh
cd 1_Flight_Computer/ukb-test
pio run
pio run -t upload
pio device monitor -b 115200
```

Port otomatik bulunamazsa seri portu açıkça belirtin:

```sh
pio device monitor -b 115200 --port <seri-port>
```

Monitörü başlatmadan önce Teensy'nin USB üzerinden bağlı olduğunu ve doğru
portun seçildiğini kontrol edin.

## 4. Test adımları

1. Tüm bağlantılar doğrulandıktan sonra Teensy'ye güç verin.
2. Seri monitörü `115200` baud'da açın.
3. Açılış mesajlarını ve her sensör için `HAZIR`/`HATA` durumunu kaydedin.
4. Yaklaşık her 500 ms'de gelen raporları gözlemleyin.
5. Barometrelerin sıcaklık ve basınç değerlerinin sayısal, kararlı ve makul
   olup olmadığını kontrol edin. Fiziksel barometre modeli doğrulanmadığından
   MS5611/MS5607 sonuçlarından hangisinin doğru olduğu varsayılmamalıdır.
6. İvmeölçer kartı hareketsizken `İVME BÜYÜKLÜĞÜ` değerinin yaklaşık `1 g`
   olduğunu; kart hareket ettirildiğinde eksenlerin değiştiğini kontrol edin.
7. Kartı döndürürken jiroskop eksenlerinin değiştiğini kontrol edin.
8. Manyetometre değerlerinin geldiğini kontrol edin. Kalibrasyon yapılmadığı
   için bu değerleri yön/başlık ölçümü olarak kullanmayın.
9. `OKUMA_HATASI`, beklenmedik yeniden başlatma veya kesilen seri çıktı olup olmadığını
   kaydedin.
10. Test bittiğinde gücü kesin; sensör bağlantılarını yalnızca sistem
    enerjisizken değiştirin.

## 5. Başarı ölçütleri

| Kontrol | Başarı ölçütü | Sonuç |
|---|---|---|
| Derleme | `pio run` hatasız tamamlandı | ☐ |
| Yükleme ve seri bağlantı | Yazılım başlıyor, çıktı 115200 baud'da okunuyor | ☐ |
| Barometre başlatma | Her bağlı barometrede PROM/CRC kontrolü başarılı | ☐ |
| Barometre verisi | İki hesaplama da geçerli sayısal değerler veriyor; model ayrıca doğrulanmalı | ☐ |
| İvmeölçer | Sensör başlıyor, hareketle değerler değişiyor, dururken büyüklük yaklaşık 1 g | ☐ |
| Jiroskop | Sensör başlıyor, döndürülünce açısal hız değerleri değişiyor | ☐ |
| Manyetometre | Sensör başlıyor ve veri veriyor; kalibrasyon yapılmadı | ☐ |
| Süreklilik | Test boyunca beklenmedik yeniden başlatma veya sürekli okuma hatası yok | ☐ |

Bir sensör bağlı değilse o sensör için `HATA` veya `OKUMA_HATASI` görülmesi
beklenebilir; sonucu test kaydında belirtin. Çıktıda `HAZIR` görülmesi, sensörün
kalibre edildiğini ya da uçuşta güvenli olduğunu göstermez.

## 6. Test kaydı

| Tarih/saat | Donanım/revizyon | Test sonucu veya hata | Yapılan işlem | Tekrar test sonucu |
|---|---|---|---|---|
|  |  |  |  |  |
|  |  |  |  |  |
|  |  |  |  |  |

## 7. Bu yazılımın kapsamı dışındakiler

- GPS ve HW-291 modüllerini başlatmaz veya test etmez.
- Sensör kalibrasyonu, basınçtan irtifa hesabı veya uçuş kontrolü yapmaz.
- Hareketsiz test, titreşim/elektromanyetik girişim (EMI), güç tüketimi ve uçuş emniyeti doğrulaması
  yerine geçmez.
