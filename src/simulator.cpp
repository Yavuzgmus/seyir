#include "seyir/simulator.hpp"

#include <cmath>
#include <stdexcept>

namespace seyir {
namespace {

// Hatalı ayarların belleği doldurmasını önler.
constexpr double kMaxSteps = 10'000'000.0;

void validate(const Mission& mission, const SimulationConfig& config) {
    if (mission.size() < 2) {
        throw std::invalid_argument("Görevde en az iki waypoint olmalı");
    }
    if (!std::isfinite(config.time_step_s) || config.time_step_s <= 0.0) {
        throw std::invalid_argument("Zaman adımı pozitif olmalı");
    }
    if (!std::isfinite(config.max_time_s) || config.max_time_s <= 0.0) {
        throw std::invalid_argument("Süre sınırı pozitif olmalı");
    }
    if (config.max_time_s / config.time_step_s > kMaxSteps) {
        throw std::invalid_argument("Süre sınırı bu zaman adımı için çok büyük");
    }
    if (!std::isfinite(config.altitude_gain) || config.altitude_gain < 0.0) {
        throw std::invalid_argument("İrtifa kazancı negatif olamaz");
    }
    if (!std::isfinite(config.lookahead_time_s) || config.lookahead_time_s <= 0.0) {
        throw std::invalid_argument("İleri bakış süresi pozitif olmalı");
    }
}

}  // namespace

SimulationResult simulate(const Mission& mission, const SimulationConfig& config) {
    validate(mission, config);
    VehicleState initial;
    initial.position = mission[0].position;
    initial.altitude_m = mission[0].altitude_m;
    initial.heading = initial_bearing(mission[0].position, mission[1].position);
    Vehicle vehicle(config.limits, config.wind, initial);
    Guidance guidance(mission, {config.lookahead_time_s * config.limits.airspeed,
                                config.capture_radius_m});
    Pid course_pid({config.course_gains.kp, config.course_gains.ki, config.course_gains.kd,
                    -config.limits.max_bank, config.limits.max_bank});

    SimulationResult result;
    std::size_t previous_waypoint = 1;
    for (std::size_t step = 0;; ++step) {
        // Çarpma, dt'yi tekrar tekrar toplamanın yuvarlama hatasını önler.
        const double time = static_cast<double>(step) * config.time_step_s;
        const VehicleState& state = vehicle.state();
        const GuidanceOutput target = guidance.update(state.position);
        const GroundVelocity velocity = vehicle.ground_velocity();
        result.telemetry.push_back({time, state, velocity.course(), velocity.speed(),
                                    target.cross_track_m, target.active_waypoint});
        if (target.finished) {
            result.status = SimulationStatus::completed;
            return result;
        }
        if (static_cast<double>(step + 1) * config.time_step_s > config.max_time_s) {
            result.status = SimulationStatus::timed_out;
            return result;
        }

        if (target.active_waypoint != previous_waypoint) {
            course_pid.reset();  // yeni bacağın hata sıçraması türeve yansımasın
            previous_waypoint = target.active_waypoint;
        }
        const double course_error = wrap_pi(target.desired_course - velocity.course());
        const double bank = course_pid.update(course_error, config.time_step_s);
        const double climb_rate =
            config.altitude_gain * (target.target_altitude_m - state.altitude_m);
        vehicle.step(bank, climb_rate, config.time_step_s);
    }
}

}  // namespace seyir
