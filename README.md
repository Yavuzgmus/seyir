# Seyir

Waypoint listesinden rota çıkaran ve sabit kanatlı bir İHA'nın bu rotayı rüzgâr altında takip etmesini simüle eden C++17 konsol uygulaması. Uçuşu CSV ve KML olarak kaydeder.

> **Durum:** Geliştirme aşamasında; v1.0.0'a hazırlanıyor.

## Dokümanlar

- [Proje dokümanı ve akış şemaları](docs/PROJE.md)
- [İş paketleri](docs/IS_PAKETLERI.md)

## Derleme

CMake 3.21+ ve C++17 destekleyen bir derleyici gerekir (Visual Studio 2022 veya g++). GoogleTest ilk yapılandırmada indirilir.

```
cmake --preset default
cmake --build --preset default
ctest --preset default
```

Program Windows'ta `build/Release/seyir.exe`, Linux'ta `build/seyir` yolunda oluşur. Visual Studio 2022'de **Dosya > Aç > Klasör** ile repo klasörünü doğrudan da açabilirsiniz.

## Kullanım

Windows'ta:

```
build\Release\seyir.exe --mission examples\gorev.csv --wind-speed 5 --wind-from 270 --csv ucus.csv --kml ucus.kml
```

Tüm seçenekler için `--help` kullanın. Çıkış kodları: 0 tamamlandı, 1 hata, 2 zaman aşımı.
