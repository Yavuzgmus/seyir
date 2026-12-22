# Seyir

[![CI](https://github.com/Yavuzgmus/seyir/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Yavuzgmus/seyir/actions/workflows/ci.yml)

Waypoint listesinden rota çıkaran ve sabit kanatlı bir İHA'nın bu rotayı rüzgâr altında takip etmesini simüle eden C++17 konsol uygulaması. Uçuşu CSV ve KML olarak kaydeder.

Seyir bir simülasyondur; gerçek uçuş planlaması veya kontrolü için kullanılmaz.

## İndirme

Windows (x64) programı [Releases](https://github.com/Yavuzgmus/seyir/releases) sayfasındadır. Zip dosyasını açın ve klasörde çalıştırın:

```
.\seyir.exe --mission examples\gorev.csv --kml ucus.kml
```

## Kaynaktan derleme

Git, CMake 3.21+ ve C++17 destekleyen bir derleyici gerekir (Visual Studio 2022 veya g++ 11+). GoogleTest ilk yapılandırmada indirilir.

```
git clone https://github.com/Yavuzgmus/seyir.git
cd seyir
cmake --preset default
cmake --build --preset default
ctest --preset default
```

Program Windows'ta `build\Release\seyir.exe`, Linux'ta `build/seyir` yolunda oluşur.

## Kullanım

Batıdan esen 5 m/s rüzgârda örnek görev:

```
build\Release\seyir.exe --mission examples\gorev.csv --wind-speed 5 --wind-from 270 --csv ucus.csv --kml ucus.kml
```

```
Durum            : tamamlandı
Süre             : 251.8 s
Uçulan mesafe    : 4799 m
Ortalama sapma   : 3.1 m
En büyük sapma   : 53.8 m
```

| Seçenek | Anlamı | Varsayılan |
| --- | --- | --- |
| `--mission DOSYA` | Görev dosyası, zorunlu | |
| `--speed M/S` | Hava hızı | 20 |
| `--wind-speed M/S` | Rüzgâr hızı, hava hızından küçük olmalı | 0 |
| `--wind-from DERECE` | Rüzgârın estiği yön (0 kuzey, 90 doğu) | 0 |
| `--max-time SANİYE` | Simülasyon süre sınırı | 3600 |
| `--csv DOSYA` | Telemetri çıktısı | Yazılmaz |
| `--kml DOSYA` | Google Earth için rota ve uçulan iz | Yazılmaz |
| `--help`, `--version` | Yardım ve sürüm | |

Çıkış kodları: 0 tamamlandı, 1 hata, 2 zaman aşımı.

## Görev dosyası

UTF-8 CSV; koordinatlar derece, irtifa metre. En az iki waypoint gerekir.

```csv
name,lat,lon,alt
KALKIS,39.9000,32.8000,100
KUZEY,39.9100,32.8000,120
```

Hazır görevler [examples](examples) klasöründedir: `gorev.csv`, `duz-bacak.csv` ve `keskin-donus.csv`.

## Dokümanlar

- [Proje dokümanı, akış şemaları ve ölçümler](docs/PROJE.md)
- [İş paketleri](docs/IS_PAKETLERI.md)

## Lisans

[MIT lisansı](LICENSE) ile yayımlanır.
