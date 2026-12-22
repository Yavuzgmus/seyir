#pragma once

#include <cstddef>
#include <filesystem>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

#include "seyir/geo.hpp"

namespace seyir {

struct Waypoint {
    std::string name;
    GeoPoint position;  // radyan
    double altitude_m = 0.0;
};

using Mission = std::vector<Waypoint>;

// Görev dosyası hatası. Mesaj, biliniyorsa satır numarasıyla başlar.
class MissionError : public std::runtime_error {
public:
    explicit MissionError(const std::string& message, std::size_t line = 0);

    // 1'den başlayan satır numarası; hata tek bir satıra ait değilse 0.
    std::size_t line() const noexcept { return line_; }

private:
    std::size_t line_;
};

// "name,lat,lon,alt" başlıklı CSV'yi okur (derece ve metre). Boş satırlar
// atlanır; tırnaklı alanlar desteklenmez. Geçersiz girdide MissionError fırlatır.
Mission parse_mission(std::istream& input);

Mission load_mission(const std::filesystem::path& path);

}  // namespace seyir
