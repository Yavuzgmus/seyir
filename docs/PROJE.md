# Seyir: Proje Dokümanı

## 1. Amaç

Seyir, bir görev dosyasındaki waypoint'leri okur, aralarındaki mesafe ve yönü hesaplar ve sabit kanatlı bir İHA'nın bu rotayı uçmasını simüle eder. Sonuçta uçuşun ne kadar sürdüğü, rotadan ne kadar sapıldığı ve rüzgârın etkisi görülebilir.

## 2. Kapsam

| v1.0'da var | v1.0'da yok |
| --- | --- |
| CSV görev dosyası okuma ve doğrulama | Gerçek İHA veya otopilot bağlantısı (MAVLink vb.) |
| Küresel dünya modeliyle mesafe ve yön hesabı | WGS84 elipsoidi |
| Kinematik araç modeli, sabit rüzgâr | Aerodinamik model, türbülans |
| PID ile rota takibi | Engelden kaçınma, otomatik rota planlama |
| Telemetri CSV'si, KML ve özet çıktısı | Grafik arayüz, canlı harita |

Seyir bir simülasyondur. Gerçek uçuş planlaması veya kontrolü için kullanılmaz.

## 3. Gereksinimler

| No | Gereksinim | İş paketi |
| --- | --- | --- |
| G1 | Görev dosyasındaki hatalar satır numarasıyla bildirilir | İP-04 |
| G2 | İki nokta arasındaki mesafe, yön ve varış noktası hesaplanır | İP-03 |
| G3 | Araç yatış, dönüş ve tırmanma sınırlarını aşmaz | İP-05 |
| G4 | Araç rüzgâr altında rota çizgisine geri döner | İP-06, İP-07 |
| G5 | Aynı girdi her zaman aynı çıktıyı verir | İP-08 |
| G6 | Simülasyon her durumda sonlanır: tamamlandı veya zaman aşımı | İP-08 |
| G7 | Uçuş CSV ve KML olarak kaydedilir, özet ekrana yazılır | İP-09 |
| G8 | Windows ve Linux'ta derlenir, testler CI'da çalışır | İP-02 |

## 4. Program akışı

```mermaid
flowchart TD
    A([Başla]) --> B[Komut satırını oku]
    B --> C{Seçenekler geçerli mi?}
    C -- Hayır --> E1[Hatayı yaz]
    C -- Evet --> D[Görev dosyasını oku]
    D --> F{Görev geçerli mi?}
    F -- Hayır --> E1
    E1 --> X1([Çıkış kodu 1])
    F -- Evet --> G[Rota bacaklarını hesapla]
    G --> H[Aracı ilk waypoint'e yerleştir]
    H --> I[Simülasyon adımı]
    I --> J{Son waypoint geçildi mi?}
    J -- Evet --> K[Durum: tamamlandı]
    J -- Hayır --> L{Süre sınırı doldu mu?}
    L -- Hayır --> I
    L -- Evet --> M[Durum: zaman aşımı]
    K --> N[CSV, KML ve özeti yaz]
    M --> N
    N --> O{Çıktılar yazıldı mı?}
    O -- Hayır --> E1
    O -- Evet --> P{Görev tamamlandı mı?}
    P -- Evet --> X0([Çıkış kodu 0])
    P -- Hayır --> X2([Çıkış kodu 2])
```

## 5. Bir simülasyon adımı

```mermaid
flowchart LR
    S[Araç durumu] --> W{Waypoint geçildi mi?}
    W -- Evet --> NX[Sonraki bacağa geç]
    W -- Hayır --> Q[Rotadan sapmayı ölç]
    NX --> Q
    Q --> R[İstenen yer rotasını hesapla]
    R --> T[PID: yatış komutu]
    T --> U[Sınırları uygula]
    U --> V[Rüzgârla birlikte konumu ilerlet]
    V --> Y[Telemetri satırını kaydet]
    Y --> S
```

## 6. Modüller

Tüm mantık `seyir_core` kütüphanesinde durur, `main.cpp` yalnızca onu çağırır. Böylece her modül tek başına test edilebilir.

| Modül | Sorumluluk | Bağımlı olduğu |
| --- | --- | --- |
| `geo` | Mesafe, yön, varış noktası, açı normalleştirme | Yok |
| `mission` | Görev dosyasını okuma ve doğrulama | `geo` |
| `vehicle` | Araç durumu, sınırlar, rüzgâr, hareket denklemleri | `geo` |
| `pid` | Genel amaçlı PID denetleyici | Yok |
| `guidance` | Aktif bacak, rotadan sapma, waypoint geçişi | `geo`, `mission` |
| `simulator` | Sabit adımlı döngü ve bitiş koşulları | Yukarıdakilerin hepsi |
| `output` | CSV, KML ve özet | `simulator` |
| `cli` | Komut satırı seçenekleri, uyarılar ve çıkış kodları | `mission`, `simulator`, `output` |

## 7. Hesap modeli

- **Birimler:** İçeride metre, saniye ve radyan; dosyalarda ve ekranda derece kullanılır. Yön 0° kuzey, saat yönünde artar.
- **Mesafe:** Haversine, dünya yarıçapı R = 6 371 000 m.
- **Rotadan sapma:** `e`, rota çizgisinin sağında pozitiftir.
- **İstenen yer rotası:** `χ_d = χ_bacak − atan(e / L)`. `L` ileri bakış mesafesidir ve hava hızıyla orantılıdır (`L = 3 s × V`); küçüldükçe araç çizgiye daha sert döner.
- **Denetim:** PID, `χ_d` ile gerçek yer rotası arasındaki farktan yatış açısı `φ` üretir. Fark her zaman ±180° aralığına indirgenir.
- **Dönüş:** `ψ' = g · tan(φ) / V`. `V` hava hızıdır ve sabittir.
- **Rüzgâr:** Yer hızı, hava hızı vektörü ile rüzgâr vektörünün toplamıdır. Rüzgâr hızı hava hızından küçük olmalıdır.
- **İrtifa:** Hedef irtifa bacağın iki ucu arasında doğrusal değişir. Tırmanma hızı, irtifa farkıyla orantılıdır ve araç sınırına kırpılır.
- **Waypoint geçişi:** Araç yakalama yarıçapına girince veya waypoint'ten geçen dik çizgiyi aşınca sonraki bacağa geçilir. İkinci koşul, ıskalanan waypoint'in çevresinde sonsuz dönmeyi önler.

**Bilinen sınırlamalar:**

- Kutupların üzerinden geçen rotalar desteklenmez; yön kuzeye göre ölçüldüğü için araç kutbu geçemez ve simülasyon zaman aşımına uğrar.
- Tırmanma sınırına göre çok dik bacaklarda hedef irtifaya ulaşılamaz. Görev yine tamamlanır, ancak irtifa farkı 20 m'yi aşarsa program uyarı verir.

## 8. Dosya biçimleri

**Görev dosyası** (girdi). En az iki waypoint gerekir, irtifa metre cinsindendir:

```csv
name,lat,lon,alt
WP1,39.9000,32.8000,100
WP2,39.9100,32.8000,120
WP3,39.9100,32.8150,120
```

**Telemetri** (çıktı):

```csv
t,lat,lon,alt,heading,course,ground_speed,bank,cross_track,active_wp
```

Açılar derece, uzunluklar metre, hızlar m/s cinsindendir. `active_wp`, hedef waypoint'in görev dosyasındaki sırasıdır ve 1'den başlar.

**KML** (çıktı): Waypoint'ler ile planlanan rota ve uçulan iz yazılır; dosya Google Earth'te açılabilir. İrtifalar yerden yükseklik olarak gösterilir.

## 9. Kullanım

```
seyir --mission gorev.csv --speed 20 --wind-speed 5 --wind-from 270 --csv ucus.csv --kml ucus.kml
```

## 10. Teknik kararlar

| Karar | Gerekçe |
| --- | --- |
| C++17 | MSVC v143 ve güncel g++ tam destekliyor |
| `.sln` yerine CMake | Windows ve Linux'ta aynı derleme; Visual Studio 2022 klasörü doğrudan açabiliyor |
| GoogleTest | SkyTrack'te de planlanan test kütüphanesi |
| Çalışma zamanında harici kütüphane yok | CSV ve KML yazmak için standart kütüphane yeterli |
| Sabit zaman adımı | Sonuçların tekrarlanabilir olması için (G5) |

## 11. Varsayılan ayarlar ve ölçümler

| Ayar | Değer |
| --- | --- |
| PID | Kp = 3, Ki = 0, Kd = 0 |
| İleri bakış süresi | 3 s |
| Yakalama yarıçapı | 30 m |
| En büyük yatış / tırmanma | 35° / 3 m/s |
| Zaman adımı | 0,05 s |

Integral terimi gerekmez, çünkü güdüm burnun yönünü değil yer rotasını izler; rüzgârın etkisi bu ölçümün içindedir.

Ayarlar 12, 20, 35 ve 60 m/s hızda, hava hızının %25'i kadar rüzgâr sekiz yönden eserken taranarak seçildi. İlk ayar (Kp = 1,5 ve sabit 60 m ileri bakış) 60 m/s hızda rotaya oturmuyor, bacağın son çeyreğinde 130 m sapıyordu. Yeni ayarda bu değer 0,5 m'dir.

20 m/s hava hızında örnek görevler:

| Görev | Rüzgâr | Süre | Ortalama sapma | En büyük sapma |
| --- | --- | --- | --- | --- |
| `gorev.csv` | Yok | 238,7 s | 2,2 m | 29,9 m |
| `gorev.csv` | 5 m/s, batıdan | 251,8 s | 3,1 m | 53,8 m |
| `duz-bacak.csv` | 5 m/s, yandan | 153,4 s | 0,1 m | 2,4 m |
| `keskin-donus.csv` | Yok | 316,4 s | 8,9 m | 116,5 m |
| `keskin-donus.csv` | 5 m/s, batıdan | 319,7 s | 9,1 m | 137,2 m |

En büyük sapmalar dönüşlerde oluşur: araç, dönüş yarıçapı (bu hızda en az 58 m) nedeniyle köşeyi keskin alamaz. Her bacağın ikinci yarısında sapma 1 cm'nin altındadır.

## 12. Riskler

| Risk | Önlem |
| --- | --- |
| PID ayarı bazı hız ve rüzgâr değerlerinde salınım yapar | Farklı hız ve rüzgâr senaryoları her değişiklikte CI'da test edilir |
| 0°/360° geçişinde ters yöne dönüş | Açı normalleştirme tek fonksiyonda toplanır ve sınır değerleriyle test edilir |
| Çok yakın waypoint'ler dönüş yarıçapına sığmaz | Görev reddedilmez, uyarı verilir; dik çizgi koşulu ilerlemeyi sağlar |
