#pragma once

namespace seyir {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kEarthRadiusM = 6'371'000.0;

constexpr double deg_to_rad(double deg) noexcept { return deg * kPi / 180.0; }
constexpr double rad_to_deg(double rad) noexcept { return rad * 180.0 / kPi; }

// Enlem ve boylam, radyan.
struct GeoPoint {
    double lat = 0.0;
    double lon = 0.0;
};

double wrap_pi(double angle) noexcept;

double wrap_two_pi(double angle) noexcept;

double distance(const GeoPoint& from, const GeoPoint& to) noexcept;

double initial_bearing(const GeoPoint& from, const GeoPoint& to) noexcept;

GeoPoint destination(const GeoPoint& from, double bearing, double distance_m) noexcept;

}  // namespace seyir
