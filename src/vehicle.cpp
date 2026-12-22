#include "seyir/vehicle.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace seyir {
namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

}  // namespace

double GroundVelocity::speed() const noexcept { return std::hypot(north, east); }

double GroundVelocity::course() const noexcept {
    return wrap_two_pi(std::atan2(east, north));
}

Vehicle::Vehicle(const VehicleLimits& limits, const Wind& wind, const VehicleState& initial)
    : limits_(limits), wind_(wind), state_(initial) {
    require(std::isfinite(limits.airspeed) && limits.airspeed > 0.0,
            "Hava hızı pozitif olmalı");
    require(limits.max_bank > 0.0 && limits.max_bank < kPi / 2.0,
            "En büyük yatış açısı 0 ile 90 derece arasında olmalı");
    require(std::isfinite(limits.max_climb_rate) && limits.max_climb_rate >= 0.0,
            "En büyük tırmanma hızı negatif olamaz");
    require(std::isfinite(wind.speed) && wind.speed >= 0.0 && std::isfinite(wind.from),
            "Rüzgâr hızı negatif olamaz ve rüzgâr değerleri sonlu olmalı");
    require(wind.speed < limits.airspeed, "Rüzgâr hızı hava hızından küçük olmalı");
    require(std::isfinite(initial.position.lat) && std::isfinite(initial.position.lon) &&
                std::isfinite(initial.altitude_m) && std::isfinite(initial.heading) &&
                std::isfinite(initial.bank),
            "Başlangıç durumu sonlu değerlerden oluşmalı");
    state_.heading = wrap_two_pi(initial.heading);
    state_.bank = std::clamp(initial.bank, -limits.max_bank, limits.max_bank);
}

void Vehicle::step(double bank_command, double climb_rate_command, double dt) {
    require(std::isfinite(dt) && dt > 0.0, "Zaman adımı pozitif olmalı");
    require(std::isfinite(bank_command) && std::isfinite(climb_rate_command),
            "Araç komutları sonlu sayı olmalı");

    state_.bank = std::clamp(bank_command, -limits_.max_bank, limits_.max_bank);
    const double climb_rate =
        std::clamp(climb_rate_command, -limits_.max_climb_rate, limits_.max_climb_rate);
    const double turn = kGravity * std::tan(state_.bank) / limits_.airspeed * dt;

    // Adımın ortasındaki yön, dönüşlerde Euler yönteminden daha doğrudur.
    const GroundVelocity velocity = velocity_at(state_.heading + turn / 2.0);
    state_.position =
        destination(state_.position, velocity.course(), velocity.speed() * dt);
    state_.heading = wrap_two_pi(state_.heading + turn);
    state_.altitude_m += climb_rate * dt;
}

GroundVelocity Vehicle::ground_velocity() const noexcept {
    return velocity_at(state_.heading);
}

GroundVelocity Vehicle::velocity_at(double heading) const noexcept {
    // Rüzgâr "from" yönünden gelir, yani ters yöne doğru iter.
    return {limits_.airspeed * std::cos(heading) - wind_.speed * std::cos(wind_.from),
            limits_.airspeed * std::sin(heading) - wind_.speed * std::sin(wind_.from)};
}

}  // namespace seyir
