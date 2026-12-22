# İş Paketleri

Her iş paketi bir GitHub issue'su ve bir pull request'tir. Paket, "Bitti sayılır" listesindeki maddeler sağlanınca kapanır.

```mermaid
flowchart LR
    subgraph F0[Faz 0: Hazırlık]
        P01[İP-01 Doküman] --> P02[İP-02 CMake, test, CI]
    end
    subgraph F1[Faz 1: Temel modüller]
        P03[İP-03 Geo]
        P04[İP-04 Görev dosyası]
        P05[İP-05 Araç modeli]
        P06[İP-06 PID]
    end
    subgraph F2[Faz 2: Simülasyon]
        P07[İP-07 Güdüm] --> P08[İP-08 Döngü]
    end
    subgraph F3[Faz 3: Ürün]
        P09[İP-09 Çıktılar] --> P10[İP-10 Komut satırı]
        P10 --> P11[İP-11 Senaryolar]
        P11 --> P12[İP-12 v1.0.0]
    end
    P02 --> P03
    P02 --> P06
    P03 --> P04
    P03 --> P05
    P04 --> P07
    P05 --> P08
    P06 --> P08
    P08 --> P09
```

## İP-01: Proje dokümanı ve akış şeması

**Faz:** 0 · **Bağımlılık:** yok

Amaç, kapsam, mimari, akış şemaları ve iş paketleri.

**Bitti sayılır**
- [ ] `docs/PROJE.md` ve `docs/IS_PAKETLERI.md` `main` dalında
- [ ] Şemalar GitHub'da hatasız görüntüleniyor

## İP-02: CMake iskeleti, GoogleTest ve CI

**Faz:** 0 · **Bağımlılık:** İP-01

`seyir_core` kütüphanesi, `seyir` programı ve test hedefi. `.sln` ve `.vcxproj` dosyaları kaldırılır.

**Bitti sayılır**
- [ ] `cmake` ile yapılandırma, derleme ve `ctest` Windows'ta hatasız
- [ ] GitHub Actions Windows ve Ubuntu'da derleyip testleri çalıştırıyor
- [ ] Derleyici uyarıları hata sayılıyor
- [ ] Program sürümü bir kez yazıyor (şu an iki kez yazıyor)

## İP-03: Coğrafi hesaplar (geo)

**Faz:** 1 · **Bağımlılık:** İP-02

Mesafe, başlangıç yönü, varış noktası ve açı normalleştirme.

**Bitti sayılır**
- [ ] 1° enlem farkı 111 195 m (±1 m) veriyor
- [ ] Kuzey, doğu, güney, batı yönleri 0°, 90°, 180°, 270° çıkıyor
- [ ] Varış noktası hesabı mesafe ve yön hesabıyla tutarlı
- [ ] 0°/360° ve ±180° sınırları test edildi

## İP-04: Görev dosyası okuma ve doğrulama (mission)

**Faz:** 1 · **Bağımlılık:** İP-03

CSV görev dosyasını waypoint listesine çevirir.

**Bitti sayılır**
- [ ] Geçerli dosya doğru okunuyor (LF, CRLF ve UTF-8 BOM dahil)
- [ ] Eksik sütun, sayı olmayan değer ve aralık dışı koordinat satır numarasıyla bildiriliyor
- [ ] İkiden az waypoint ve art arda aynı konum reddediliyor
- [ ] `examples/` altında en az bir örnek görev var

## İP-05: Araç modeli ve rüzgâr (vehicle)

**Faz:** 1 · **Bağımlılık:** İP-03

Sabit hava hızlı kinematik model; yatış ve tırmanma sınırları, sabit rüzgâr.

**Bitti sayılır**
- [ ] Rüzgârsız düz uçuşta gidilen yol hız × süre ile uyuşuyor
- [ ] Sabit yatışta dönüş yarıçapı `V² / (g · tan φ)` değerine %1 içinde yakın
- [ ] Yan rüzgârda sürüklenme vektör toplamıyla uyuşuyor
- [ ] Sınırları aşan komutlar kırpılıyor

## İP-06: PID denetleyici (pid)

**Faz:** 1 · **Bağımlılık:** İP-02

Çıkış sınırı ve integral birikme koruması olan genel PID.

**Bitti sayılır**
- [ ] P, I ve D terimleri ayrı ayrı test edildi
- [ ] Çıkış sınırda kaldığında integral büyümüyor
- [ ] `reset()` sonrası önceki durumdan iz kalmıyor

## İP-07: Güdüm ve waypoint geçişi (guidance)

**Faz:** 2 · **Bağımlılık:** İP-04

Aktif bacağı seçer, rotadan sapmayı ve istenen yer rotasını hesaplar.

**Bitti sayılır**
- [ ] Çizginin sağında sapma pozitif, solunda negatif
- [ ] Çizginin üzerinde istenen rota bacağın yönüne eşit
- [ ] Yakalama yarıçapı ve dik çizgi koşulları ayrı ayrı test edildi
- [ ] Son waypoint'ten sonra görev bitti bilgisi veriliyor

## İP-08: Simülasyon döngüsü (simulator)

**Faz:** 2 · **Bağımlılık:** İP-05, İP-06, İP-07

Modülleri sabit zaman adımıyla birleştirir ve telemetriyi toplar.

**Bitti sayılır**
- [ ] Rüzgârsız örnek görev tamamlanıyor
- [ ] Aynı girdiyle iki çalıştırma birebir aynı telemetriyi veriyor
- [ ] Tamamlanamayan görev süre sınırında duruyor
- [ ] Rüzgâr hızı hava hızına eşit veya büyükse başlamadan hata veriliyor

## İP-09: CSV, KML ve özet çıktıları (output)

**Faz:** 3 · **Bağımlılık:** İP-08

Telemetri CSV'si, planlanan ve uçulan rotayı içeren KML, ekran özeti.

**Bitti sayılır**
- [ ] CSV başlığı ve sütunları dokümandakiyle aynı
- [ ] KML geçerli XML; waypoint adlarındaki özel karakterler kaçırılıyor
- [ ] Özet; durum, süre, uçulan mesafe, ortalama ve en büyük sapmayı gösteriyor
- [ ] Yazılamayan dosya hata olarak bildiriliyor

## İP-10: Komut satırı arayüzü (cli)

**Faz:** 3 · **Bağımlılık:** İP-09

Seçenekler, `--help`, `--version` ve çıkış kodları.

**Bitti sayılır**
- [ ] Program tek komutla görev dosyasından çıktılara gidiyor
- [ ] Bilinmeyen seçenek ve hatalı değer anlaşılır mesaj veriyor
- [ ] Çıkış kodları: 0 tamamlandı, 1 hata, 2 zaman aşımı
- [ ] Windows konsolunda Türkçe karakterler düzgün görünüyor

## İP-11: Uçtan uca senaryolar ve PID ayarı

**Faz:** 3 · **Bağımlılık:** İP-10

Rüzgârsız, yan rüzgârlı ve keskin dönüşlü görevlerle doğrulama.

**Bitti sayılır**
- [ ] Üç senaryo CI'da test olarak çalışıyor
- [ ] Hava hızının %25'i kadar yan rüzgârda, uzun düz bacakta yerleşmiş sapma 5 m'nin altında
- [ ] Varsayılan PID değerleri ve ölçülen sonuçlar dokümana yazıldı

## İP-12: Kullanım kılavuzu ve v1.0.0 sürümü

**Faz:** 3 · **Bağımlılık:** İP-11

README'nin tamamlanması ve ilk sürümün yayımlanması.

**Bitti sayılır**
- [ ] README'deki komutlar temiz bir kopyada denendi
- [ ] README'de örnek çıktı ve CI rozeti var
- [ ] `v1.0.0` etiketi ve Windows programını içeren GitHub sürümü yayımlandı
