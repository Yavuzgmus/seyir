#include "seyir/guidance.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace seyir {
namespace {

struct LegPosition {
    double length = 0.0;       // bacak uzunluğu, m
    double along = 0.0;        // bacak başından izdüşüme uzaklık, m
    double cross_track = 0.0;  // m, sağda pozitif
};

LegPosition locate(const GeoPoint& from, const GeoPoint& to, const GeoPoint& position) {
    const double angular = distance(from, position) / kEarthRadiusM;
    const double offset = initial_bearing(from, position) - initial_bearing(from, to);
    return {distance(from, to),
            kEarthRadiusM * std::atan2(std::sin(angular) * std::cos(offset), std::cos(angular)),
            kEarthRadiusM * std::asin(std::sin(angular) * std::sin(offset))};
}

// Büyük dairenin yönü bacak boyunca değişir. Yön, sayısal olarak kararlı kalması
// için izdüşüm noktasından uzaktaki uca göre hesaplanır.
double leg_course(const GeoPoint& from, const GeoPoint& to, const LegPosition& leg) {
    const GeoPoint nearest = destination(from, initial_bearing(from, to), leg.along);
    return leg.along < leg.length / 2.0 ? initial_bearing(nearest, to)
                                        : initial_bearing(nearest, from) + kPi;
}

}  // namespace

Guidance::Guidance(Mission mission, const GuidanceConfig& config)
    : mission_(std::move(mission)), config_(config) {
    if (mission_.size() < 2) {
        throw std::invalid_argument("Görevde en az iki waypoint olmalı");
    }
    if (!std::isfinite(config.lookahead_m) || config.lookahead_m <= 0.0) {
        throw std::invalid_argument("İleri bakış mesafesi pozitif olmalı");
    }
    if (!std::isfinite(config.capture_radius_m) || config.capture_radius_m <= 0.0) {
        throw std::invalid_argument("Yakalama yarıçapı pozitif olmalı");
    }
}

GuidanceOutput Guidance::update(const GeoPoint& position) {
    LegPosition leg;
    while (true) {
        const GeoPoint& to = mission_[active_].position;
        leg = locate(mission_[active_ - 1].position, to, position);
        const bool passed = distance(position, to) <= config_.capture_radius_m ||
                            leg.along >= leg.length;
        if (!passed) {
            break;
        }
        if (active_ + 1 == mission_.size()) {
            finished_ = true;
            break;
        }
        ++active_;
    }

    const Waypoint& from = mission_[active_ - 1];
    const Waypoint& to = mission_[active_];
    const double progress = std::clamp(leg.along / leg.length, 0.0, 1.0);
    const double correction = std::atan(leg.cross_track / config_.lookahead_m);

    GuidanceOutput output;
    output.active_waypoint = active_;
    output.cross_track_m = leg.cross_track;
    output.desired_course =
        wrap_two_pi(leg_course(from.position, to.position, leg) - correction);
    output.target_altitude_m =
        from.altitude_m + progress * (to.altitude_m - from.altitude_m);
    output.finished = finished_;
    return output;
}

}  // namespace seyir
