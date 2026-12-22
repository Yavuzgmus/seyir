#include "seyir/geo.hpp"

#include <algorithm>
#include <cmath>

namespace seyir {

double wrap_pi(double angle) noexcept {
    const double wrapped = std::remainder(angle, 2.0 * kPi);
    return wrapped <= -kPi ? kPi : wrapped;
}

double wrap_two_pi(double angle) noexcept {
    double wrapped = std::fmod(angle, 2.0 * kPi);
    if (wrapped < 0.0) {
        wrapped += 2.0 * kPi;
    }
    // Çok küçük negatif açılar yuvarlanınca tam 2*pi olabilir.
    return wrapped >= 2.0 * kPi ? 0.0 : wrapped;
}

double distance(const GeoPoint& from, const GeoPoint& to) noexcept {
    const double sin_lat = std::sin((to.lat - from.lat) / 2.0);
    const double sin_lon = std::sin((to.lon - from.lon) / 2.0);
    const double a =
        sin_lat * sin_lat + std::cos(from.lat) * std::cos(to.lat) * sin_lon * sin_lon;
    return 2.0 * kEarthRadiusM * std::asin(std::sqrt(std::min(a, 1.0)));
}

double initial_bearing(const GeoPoint& from, const GeoPoint& to) noexcept {
    if (from.lat == to.lat && from.lon == to.lon) {
        return 0.0;
    }
    const double d_lon = to.lon - from.lon;
    const double y = std::sin(d_lon) * std::cos(to.lat);
    const double x = std::cos(from.lat) * std::sin(to.lat) -
                     std::sin(from.lat) * std::cos(to.lat) * std::cos(d_lon);
    return wrap_two_pi(std::atan2(y, x));
}

GeoPoint destination(const GeoPoint& from, double bearing, double distance_m) noexcept {
    const double d = distance_m / kEarthRadiusM;
    const double sin_lat = std::sin(from.lat) * std::cos(d) +
                           std::cos(from.lat) * std::sin(d) * std::cos(bearing);
    const double lat = std::asin(std::clamp(sin_lat, -1.0, 1.0));
    const double lon =
        from.lon + std::atan2(std::sin(bearing) * std::sin(d) * std::cos(from.lat),
                              std::cos(d) - std::sin(from.lat) * sin_lat);
    return {lat, wrap_pi(lon)};
}

}  // namespace seyir
