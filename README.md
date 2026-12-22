# Seyir

Waypoint listesinden rota çıkaran ve sabit kanatlı bir İHA'nın bu rotayı rüzgâr altında takip etmesini simüle eden C++17 konsol uygulaması. Uçuşu CSV ve KML olarak kaydeder.

> **Durum:** Geliştirme aşamasında. Modüller yazılıyor; program henüz yalnızca sürümünü yazdırıyor.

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
