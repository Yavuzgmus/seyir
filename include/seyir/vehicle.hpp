#pragma once

#include "seyir/geo.hpp"

namespace seyir {

inline constexpr double kGravity = 9.80665;  // m/s^2

struct VehicleLimits {
    double airspeed = 20.0;  // m/s, sabit
    double max_bank = deg_to_rad(35.0);
    double max_climb_rate = 3.0;  // m/s
};

struct Wind {
    double speed = 0.0;  // m/s
    double from = 0.0;   // rüzgârın estiği yön, radyan (0 = kuzeyden)
};

struct VehicleState {
    GeoPoint position;
    double altitude_m = 0.0;
    double heading = 0.0;  // burnun yönü, [0, 2*pi)
    double bank = 0.0;     // pozitif = sağa yatış
};

struct GroundVelocity {
    double north = 0.0;  // m/s
    double east = 0.0;   // m/s

    double speed() const noexcept;
    double course() const noexcept;  // yer rotası, [0, 2*pi)
};

// Sabit hava hızlı, koordineli dönüş yapan kinematik sabit kanat modeli.
class Vehicle {
public:
    // Sınırlar geçersizse veya rüzgâr hava hızına ulaşıyorsa
    // std::invalid_argument fırlatır.
    Vehicle(const VehicleLimits& limits, const Wind& wind, const VehicleState& initial);

    // Komutları sınırlara kırpar ve durumu dt saniye ilerletir. dt pozitif
    // değilse veya komutlar sonlu değilse std::invalid_argument fırlatır.
    void step(double bank_command, double climb_rate_command, double dt);

    const VehicleState& state() const noexcept { return state_; }
    GroundVelocity ground_velocity() const noexcept;

private:
    GroundVelocity velocity_at(double heading) const noexcept;

    VehicleLimits limits_;
    Wind wind_;
    VehicleState state_;
};

}  // namespace seyir
