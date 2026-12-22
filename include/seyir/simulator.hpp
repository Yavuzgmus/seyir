#pragma once

#include <cstddef>
#include <vector>

#include "seyir/guidance.hpp"
#include "seyir/mission.hpp"
#include "seyir/pid.hpp"
#include "seyir/vehicle.hpp"

namespace seyir {

struct CourseGains {
    double kp = 3.0;
    double ki = 0.0;
    double kd = 0.0;
};

struct SimulationConfig {
    VehicleLimits limits;
    Wind wind;
    double lookahead_time_s = 3.0;
    double capture_radius_m = 30.0;
    CourseGains course_gains;
    double altitude_gain = 0.5;
    double time_step_s = 0.05;
    double max_time_s = 3600.0;
};

enum class SimulationStatus { completed, timed_out };

struct TelemetrySample {
    double time_s = 0.0;
    VehicleState vehicle;
    double course = 0.0;
    double ground_speed = 0.0;
    double cross_track_m = 0.0;
    std::size_t active_waypoint = 0;
};

struct SimulationResult {
    SimulationStatus status = SimulationStatus::timed_out;
    std::vector<TelemetrySample> telemetry;
};

SimulationResult simulate(const Mission& mission, const SimulationConfig& config);

}  // namespace seyir
