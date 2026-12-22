#pragma once

#include <cstddef>

#include "seyir/mission.hpp"

namespace seyir {

struct GuidanceConfig {
    double lookahead_m = 60.0;
    double capture_radius_m = 30.0;
};

struct GuidanceOutput {
    std::size_t active_waypoint = 1;
    double cross_track_m = 0.0;  // rota çizgisinin sağında pozitif
    double desired_course = 0.0;
    double target_altitude_m = 0.0;
    bool finished = false;
};

class Guidance {
public:
    Guidance(Mission mission, const GuidanceConfig& config);

    GuidanceOutput update(const GeoPoint& position);

private:
    Mission mission_;
    GuidanceConfig config_;
    std::size_t active_ = 1;
    bool finished_ = false;
};

}  // namespace seyir
