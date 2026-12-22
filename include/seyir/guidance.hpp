#pragma once

#include <cstddef>

#include "seyir/mission.hpp"

namespace seyir {

struct GuidanceConfig {
    double lookahead_m = 60.0;       // küçüldükçe çizgiye daha sert döner
    double capture_radius_m = 30.0;  // waypoint'in geçilmiş sayıldığı uzaklık
};

struct GuidanceOutput {
    std::size_t active_waypoint = 1;  // hedef waypoint'in görevdeki sırası
    double cross_track_m = 0.0;       // rota çizgisinin sağında pozitif
    double desired_course = 0.0;      // istenen yer rotası, [0, 2*pi)
    double target_altitude_m = 0.0;   // bacak boyunca doğrusal değişir
    bool finished = false;            // son waypoint geçildi
};

// Waypoint'ler arasındaki bacakları sırayla izler.
class Guidance {
public:
    // Görevde ikiden az waypoint varsa veya ayarlar pozitif değilse
    // std::invalid_argument fırlatır.
    Guidance(Mission mission, const GuidanceConfig& config);

    // Verilen konuma göre gerekirse sonraki bacağa geçer ve komutları hesaplar.
    GuidanceOutput update(const GeoPoint& position);

private:
    Mission mission_;
    GuidanceConfig config_;
    std::size_t active_ = 1;
    bool finished_ = false;
};

}  // namespace seyir
