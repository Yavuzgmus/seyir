#pragma once

#include "seyir/geo.hpp"

namespace seyir {

inline constexpr double kGravity = 9.80665;

struct VehicleLimits {
    double airspeed = 20.0;
    double max_bank = deg_to_rad(35.0);
    double max_climb_rate = 3.0;
};

struct Wind {
    double speed = 0.0;
    double from = 0.0;  // rüzgârın estiği yön, radyan (0 = kuzeyden)
};

struct VehicleState {
    GeoPoint position;
    double altitude_m = 0.0;
    double heading = 0.0;
    double bank = 0.0;
};

struct GroundVelocity {
    double north = 0.0;
    double east = 0.0;

    double speed() const noexcept;
    double course() const noexcept;
};

class Vehicle {
public:
    Vehicle(const VehicleLimits& limits, const Wind& wind, const VehicleState& initial);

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
